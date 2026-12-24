#include "License.h"

namespace lumen
{
namespace
{
juce::var obj (std::initializer_list<std::pair<const char*, juce::var>> props)
{
    auto* o = new juce::DynamicObject();
    for (auto& p : props) o->setProperty (p.first, p.second);
    return juce::var (o);
}

juce::String errorOf (const LicenseReply& r) { return r.body.getProperty ("error", juce::var()).toString(); }

bool looksLikeKey (const juce::String& k)
{
    // LUMEN-XXXXX-XXXXX-XXXXX-XXXXX
    const auto parts = juce::StringArray::fromTokens (k, "-", "");
    if (parts.size() != 5 || parts[0] != "LUMEN") return false;
    for (int i = 1; i < 5; ++i)
        if (parts[i].length() != 5 || ! parts[i].containsOnly ("ABCDEFGHJKLMNPQRSTUVWXYZ23456789")) return false;
    return true;
}

LicenseReply httpPost (const juce::String& base, const juce::String& path, const juce::var& body)
{
    LicenseReply r;
    int status = 0;
    auto url = juce::URL (base + path).withPOSTData (juce::JSON::toString (body, true));
    auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inPostData)
                       .withExtraHeaders ("Content-Type: application/json\r\n")
                       .withConnectionTimeoutMs (6000)
                       .withNumRedirectsToFollow (0)
                       .withStatusCode (&status)
                       .withHttpRequestCmd ("POST");
    if (auto stream = url.createInputStream (options))
    {
        const auto text = stream->readEntireStreamAsString();
        r.body = juce::JSON::parse (text);
        r.networkError = false;
        r.status = status;
        if (r.status == 0) // some platforms don't report the status for error replies: infer it
        {
            if ((bool) r.body.getProperty ("ok", false)) r.status = 200;
            else
            {
                const auto e = errorOf (r);
                r.status = e == "device_limit" ? 409 : (e == "revoked" || e == "refunded" || e == "email_mismatch") ? 403
                         : (e == "invalid_key" || e == "not_activated") ? 404 : e == "too_many_resets" ? 429 : 400;
            }
        }
    }
    return r;
}
}

//==============================================================================
LicenseManager::LicenseManager (Options o) : juce::Thread ("Lumen licence"), opt (std::move (o))
{
    if (opt.folder == juce::File()) opt.folder = defaultFolder();
}

LicenseManager::~LicenseManager()
{
    signalThreadShouldExit();
    notify();
    stopThread (8000); // a request in flight ends within its 6 second timeout
}

juce::File LicenseManager::defaultFolder()
{
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    base = base.getChildFile ("Application Support");
   #endif
    return base.getChildFile ("Lumen Audio");
}

juce::String LicenseManager::hashDeviceId (const juce::String& rawId)
{
    return juce::SHA256 (("lumen-device-v1|" + rawId).toUTF8()).toHexString();
}

juce::String LicenseManager::deviceId() const
{
    if (opt.deviceId.isNotEmpty()) return hashDeviceId (opt.deviceId);
    auto raw = juce::SystemStats::getUniqueDeviceID();
    if (raw.isEmpty()) raw = juce::SystemStats::getComputerName() + "|" + juce::SystemStats::getCpuModel();
    return hashDeviceId (raw);
}

juce::int64 LicenseManager::now() const
{
    return opt.now ? opt.now() : juce::Time::currentTimeMillis() / 1000;
}

juce::var LicenseManager::makeBody (const juce::String& key) const
{
    return obj ({ { "key", key }, { "deviceId", deviceId() },
                  { "platform", juce::SystemStats::getOperatingSystemType() & juce::SystemStats::MacOSX ? "Mac"
                              : juce::SystemStats::getOperatingSystemType() & juce::SystemStats::Windows ? "Windows" : "Other" },
                  { "version", opt.version } });
}

juce::String LicenseManager::getMessage() const { const juce::ScopedLock sl (lock); return message; }

juce::String LicenseManager::getPurchaseUrl() const
{
    const juce::ScopedLock sl (lock);
    return serverPurchaseUrl.isNotEmpty() ? serverPurchaseUrl : opt.purchaseUrl;
}

juce::String LicenseManager::getMaskedKey() const
{
    const juce::ScopedLock sl (lock);
    return saved.key.length() >= 5 ? "LUMEN-*****-*****-*****-" + saved.key.getLastCharacters (5) : juce::String();
}

void LicenseManager::setState (LicenseState s) { state = s; ++revision; }
void LicenseManager::setMessage (const juce::String& m) { { const juce::ScopedLock sl (lock); message = m; } ++revision; }

void LicenseManager::load()
{
    const juce::ScopedLock sl (lock);
    saved = {};
    const auto v = juce::JSON::parse (opt.folder.getChildFile ("license.json"));
    if (auto* o = v.getDynamicObject())
    {
        saved.key = o->getProperty ("key").toString();
        saved.lastValidated = (juce::int64) o->getProperty ("lastValidated");
        if (! looksLikeKey (saved.key)) saved = {};
    }
}

void LicenseManager::save() const
{
    const juce::ScopedLock sl (lock);
    const auto file = opt.folder.getChildFile ("license.json");
    if (saved.key.isEmpty()) { file.deleteFile(); return; }
    if (opt.folder.createDirectory().failed()) return;
    file.replaceWithText (juce::JSON::toString (obj ({ { "key", saved.key }, { "lastValidated", (juce::int64) saved.lastValidated } })));
}

//==============================================================================
void LicenseManager::run()
{
    while (! threadShouldExit())
    {
        std::function<void()> task;
        {
            const juce::ScopedLock sl (lock);
            if (! tasks.empty()) { task = std::move (tasks.front()); tasks.pop_front(); }
        }
        if (task) task(); else wait (-1);
    }
}

void LicenseManager::enqueue (std::function<void()> task)
{
    if (! opt.async) { task(); return; }
    { const juce::ScopedLock sl (lock); tasks.push_back (std::move (task)); }
    if (! isThreadRunning()) startThread();
    notify();
}

LicenseReply LicenseManager::post (const juce::String& path, const juce::var& body)
{
    auto r = opt.transport ? opt.transport (path, body) : httpPost (opt.baseUrl, path, body);
    // A server error, a rate limit or a reply that isn't JSON (e.g. a Cloudflare error page) says nothing about the key.
    // Treat it like "no connection", so a paying customer inside the offline grace period isn't switched off by an outage.
    if (! r.networkError && (r.status >= 500 || r.status == 429 || ! r.body.isObject())) r.networkError = true;
    return r;
}

//==============================================================================
void LicenseManager::start()
{
    load();
    juce::String key; juce::int64 last;
    { const juce::ScopedLock sl (lock); key = saved.key; last = saved.lastValidated; }
    if (key.isEmpty()) { setState (LicenseState::Unlicensed); return; }

    const auto age = now() - last;
    const bool inGrace = age >= 0 && age <= (juce::int64) opt.graceDays * 86400;
    if (inGrace)
    {
        setState (LicenseState::Licensed);                            // works offline within the grace period
        if (age >= (juce::int64) opt.recheckHours * 3600) enqueue ([this] { doValidate(); });
    }
    else
    {
        setState (LicenseState::Checking);
        enqueue ([this] { doValidate(); });
    }
}

void LicenseManager::activate (const juce::String& rawKey)
{
    const auto key = rawKey.trim().toUpperCase();
    if (! looksLikeKey (key)) { setState (LicenseState::Unlicensed); setMessage ("That doesn't look like a Lumen key. It looks like LUMEN-XXXXX-XXXXX-XXXXX-XXXXX."); return; }
    setMessage ({});
    setState (LicenseState::Checking);
    enqueue ([this, key] { doActivate (key, true); });
}

void LicenseManager::deactivate()
{
    juce::String key;
    { const juce::ScopedLock sl (lock); key = saved.key; }
    if (key.isEmpty()) { setState (LicenseState::Unlicensed); return; }
    const auto previous = state.load();
    setState (LicenseState::Checking);
    enqueue ([this, key, previous]
    {
        const auto r = post ("/v1/deactivate", makeBody (key));
        if (r.networkError)
        {
            setMessage ("Connect to the internet to deactivate this computer.");
            setState (previous);
            return;
        }
        { const juce::ScopedLock sl (lock); saved = {}; }
        save();
        setMessage ("This computer has been deactivated. You can now use your key on another computer.");
        setState (LicenseState::Unlicensed);
    });
}

void LicenseManager::freeUpComputers (const juce::String& email)
{
    juce::String key;
    { const juce::ScopedLock sl (lock); key = pendingKey; }
    if (key.isEmpty()) return;
    setState (LicenseState::Checking);
    enqueue ([this, key, email]
    {
        auto body = makeBody (key);
        body.getDynamicObject()->setProperty ("email", email.trim());
        const auto r = post ("/v1/reset-devices", body);
        if (r.networkError) { setMessage ("Couldn't reach the licence server. Check your internet connection."); setState (LicenseState::LimitReached); return; }
        if (r.status == 200) { doActivate (key, true); return; }
        const auto e = errorOf (r);
        setMessage (e == "email_mismatch" ? "That email doesn't match the one used to buy this key."
                  : e == "too_many_resets" ? "You've freed up computers too many times this month. Please email support@lumenaudiovst.com."
                  : "Couldn't free up your computers. Please email support@lumenaudiovst.com.");
        setState (LicenseState::LimitReached);
    });
}

void LicenseManager::useDifferentKey()
{
    { const juce::ScopedLock sl (lock); pendingKey = {}; }
    setMessage ({});
    setState (LicenseState::Unlicensed);
}

void LicenseManager::doActivate (const juce::String& key, bool userInitiated)
{
    finishActivation (key, post ("/v1/activate", makeBody (key)), userInitiated);
}

void LicenseManager::finishActivation (const juce::String& key, const LicenseReply& r, bool userInitiated)
{
    if (r.networkError)
    {
        if (userInitiated) setMessage ("Couldn't reach the licence server. Check your internet connection and try again.");
        setState (LicenseState::Unlicensed);
        return;
    }
    const auto err = errorOf (r);
    if (r.status == 200 && (bool) r.body.getProperty ("ok", false))
    {
        { const juce::ScopedLock sl (lock); saved.key = key; saved.lastValidated = now(); pendingKey = {}; }
        save();
        const int max = (int) r.body.getProperty ("maxDevices", 2);
        maxDevices = max > 0 ? max : 2;
        setMessage ("Thank you! Lumen is activated on this computer.");
        setState (LicenseState::Licensed);
        return;
    }
    if (r.status == 409)
    {
        { const juce::ScopedLock sl (lock);
          pendingKey = key;
          serverPurchaseUrl = r.body.getProperty ("purchaseUrl", juce::var()).toString(); }
        const int max = (int) r.body.getProperty ("maxDevices", 2);
        maxDevices = max > 0 ? max : 2;
        setMessage ("This key is already active on " + juce::String (maxDevices.load()) + " computers.");
        setState (LicenseState::LimitReached);
        return;
    }
    if (r.status == 403)
    {
        setMessage (err == "refunded" ? "This licence was refunded, so it no longer works."
                                      : "This licence has been switched off. Please email support@lumenaudiovst.com.");
        setState (LicenseState::Revoked);
        return;
    }
    if (r.status == 404 || err == "invalid_key")
    {
        { const juce::ScopedLock sl (lock); if (saved.key == key) saved = {}; }
        save();
        setMessage ("That key isn't valid. Check it and try again.");
        setState (LicenseState::Unlicensed);
        return;
    }
    setMessage ("Something went wrong (code " + juce::String (r.status) + "). Please try again later.");
    setState (LicenseState::Unlicensed);
}

void LicenseManager::doValidate()
{
    juce::String key; juce::int64 last;
    { const juce::ScopedLock sl (lock); key = saved.key; last = saved.lastValidated; }
    if (key.isEmpty()) { setState (LicenseState::Unlicensed); return; }

    const auto r = post ("/v1/validate", makeBody (key));
    const bool inGrace = now() - last <= (juce::int64) opt.graceDays * 86400;

    if (r.networkError)
    {
        if (inGrace) { setState (LicenseState::Licensed); return; }
        setMessage ("Connect to the internet so Lumen can re-check your licence.");
        setState (LicenseState::Offline);
        return;
    }
    if (r.status == 200)
    {
        { const juce::ScopedLock sl (lock); saved.lastValidated = now(); }
        save();
        setState (LicenseState::Licensed);
        return;
    }
    if (r.status == 404 && errorOf (r) == "not_activated") { doActivate (key, false); return; } // slot was freed: take it again
    finishActivation (key, r, false);
}
}
