#pragma once
#include <juce_core/juce_core.h>
#include <juce_cryptography/juce_cryptography.h>
#include <atomic>
#include <deque>
#include <functional>

namespace lumen
{
// Licence keys: a key works on 2 computers. Talks to the licence server (see licensing/).
// All network work happens on a background thread. The audio thread only reads isUsable().

enum class LicenseState
{
    Unlicensed,   // no key, or the key was not accepted
    Checking,     // talking to the server
    Licensed,     // this computer is activated
    LimitReached, // the key is already on its maximum number of computers
    Revoked,      // refunded, disputed or switched off
    Offline       // saved key is older than the grace period and the server can't be reached
};

struct LicenseReply
{
    int status = 0;
    juce::var body;
    bool networkError = true;
};
using LicenseTransport = std::function<LicenseReply (const juce::String& path, const juce::var& body)>;

class LicenseManager : private juce::Thread
{
public:
    struct Options
    {
        LicenseTransport transport;              // empty = real HTTPS to baseUrl
        juce::String baseUrl;                    // e.g. https://lumen-license.example.workers.dev
        juce::File folder;                       // where license.json is kept; empty = the user's app-data folder
        juce::String deviceId;                   // empty = derived from this computer
        std::function<juce::int64()> now;        // seconds since 1970; empty = the real clock
        juce::String version { "1.0" };
        juce::String purchaseUrl;                // fallback if the server doesn't send one
        int graceDays = 30;                      // how long Lumen works without reaching the server
        int recheckHours = 12;                   // how often Lumen re-checks at start-up
        bool async = true;                       // false = run requests inline (tests)
    };

    explicit LicenseManager (Options);
    ~LicenseManager() override;

    void start();                                // load the saved key and check it
    void activate (const juce::String& key);
    void deactivate();                           // frees this computer's slot
    void freeUpComputers (const juce::String& purchaseEmail); // frees all slots of the pending key
    void useDifferentKey();                      // leave the "limit reached" screen

    LicenseState getState() const noexcept { return state.load(); }
    bool isUsable() const noexcept { return state.load() == LicenseState::Licensed; }
    int getRevision() const noexcept { return revision.load(); } // changes whenever state or message change
    int getMaxDevices() const noexcept { return maxDevices.load(); }
    juce::String getMessage() const;
    juce::String getPurchaseUrl() const;
    juce::String getMaskedKey() const;

    static juce::String hashDeviceId (const juce::String& rawId);
    static juce::File defaultFolder();

private:
    struct Saved { juce::String key; juce::int64 lastValidated = 0; };

    void run() override;
    void enqueue (std::function<void()> task);
    LicenseReply post (const juce::String& path, const juce::var& body);

    void doActivate (const juce::String& key, bool userInitiated);
    void doValidate();
    void finishActivation (const juce::String& key, const LicenseReply&, bool userInitiated);

    juce::int64 now() const;
    juce::String deviceId() const;
    juce::var makeBody (const juce::String& key) const;
    void load();
    void save() const;
    void setState (LicenseState s);
    void setMessage (const juce::String&);

    Options opt;
    Saved saved;
    juce::String pendingKey;                     // key that hit the device limit, for freeUpComputers()
    juce::String serverPurchaseUrl;

    std::atomic<LicenseState> state { LicenseState::Unlicensed };
    std::atomic<int> revision { 0 }, maxDevices { 2 };
    mutable juce::CriticalSection lock;          // guards message, saved, pendingKey, serverPurchaseUrl, tasks
    juce::String message;
    std::deque<std::function<void()>> tasks;
};
}
