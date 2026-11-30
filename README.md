# AI Personal Finance Manager (C++)

A C++20 and SQLite finance tracker with account registration, sign-in, and per-account transaction isolation.

## Features
- Username/password registration and login
- Passwords stored as salted PBKDF2-HMAC-SHA256 hashes (310,000 iterations)
- Random, HttpOnly, SameSite=Strict session cookies with a 12-hour lifetime
- Per-user transaction ownership enforced in SQL queries and deletes
- Basic per-IP registration/login throttling
- Income and expense tracking, category summaries, and a historical-average baseline forecast

The classifier uses transparent keyword rules, not a trained AI model. The forecast is a historical average, not financial advice.

## Build
Requirements: CMake 3.20+, C++20 compiler, SQLite3 development package, OpenSSL development package, and internet access for CMake FetchContent dependencies.

```sh
cmake -S . -B build
cmake --build build -j
./build/finance_manager
```

Open http://localhost:8080. For local HTTP development, leave COOKIE_SECURE unset. Set COOKIE_SECURE=true behind HTTPS (the Docker image defaults to true).

## Account rules
- Usernames: 3-32 letters, digits, dot, underscore, or hyphen.
- Passwords: 12-128 characters. Choose a unique password.
- Sessions are held in server memory and expire after 12 hours; restarting the server signs everyone out.
- There is no password reset or email verification yet.

## Deployment and privacy
- Set FINANCE_DB to a persistent disk path. On Render, mount a persistent disk at /var/data.
- Serve only over HTTPS and keep COOKIE_SECURE=true.
- Do not add CORS wildcard access. The app is designed to serve its UI and API from the same origin.
- Existing pre-authentication transaction rows are renamed to an unassigned legacy table and are not exposed to newly registered accounts.
- This is an educational starter, not a security-audited financial service. Do not store bank credentials, card numbers, or sensitive financial identifiers. Use sample data until the app has been independently reviewed.

## API
- POST /api/auth/register
- POST /api/auth/login
- POST /api/auth/logout
- GET /api/auth/me
- GET /api/health
- GET /api/transactions (authenticated)
- POST /api/transactions (authenticated)
- DELETE /api/transactions/{id} (authenticated)
- GET /api/summary (authenticated)
- GET /api/insights (authenticated)
- GET /api/classify?description=... (authenticated)
