# Security

Please report a vulnerability privately to **security@nace.ai**, not in a public issue. Include what you found, how
to reproduce it and the Kapitsa version (`kapitsa --version`). We will acknowledge your report and keep you informed
until it is fixed.

Kapitsa's server listens on `127.0.0.1:8888` by default: only this Mac reaches it. `--host 0.0.0.0` opens it to the
network, where the Macs of a network find and use each other's models (docs/usage.md, "Several Macs") and anyone who
can reach the port can use the model; give `--api-key` with it, which the server warns about when it is missing. On
any address the server refuses requests whose `Host` is not one of its own names (DNS rebinding) and browser requests
from other sites' pages (`Origin`, `Sec-Fetch-Site`), and fetches image URLs from the public internet only
(docs/usage.md, "API keys and network access").
