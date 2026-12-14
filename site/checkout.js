// Stripe Payment Link. Every "Buy" button on the page uses it.
// Payment Links are public URLs, so it is safe to keep here.
// Never put a Stripe secret key (sk_live_...) in this file.
window.LUMEN_CHECKOUT_URL = "https://buy.stripe.com/00weVecaK02fdpM41q6Ri03";

// Licence server: the thank-you page shows the buyer's key from here (it must match licensing/server-url.txt).
window.LUMEN_LICENSE_API = "https://lumen-license.lumenaudio.workers.dev";
