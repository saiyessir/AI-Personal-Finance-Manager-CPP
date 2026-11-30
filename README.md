# AI Personal Finance Manager (C++)

A lightweight personal-finance web app built with C++20, SQLite, and a browser dashboard.

## Features
- Record income and expenses
- SQLite persistence
- Automatic expense categorization using transparent keyword rules
- Balance, income, expense, and category summaries
- Monthly spending baseline based on observed monthly averages
- JSON API and responsive browser UI

> The classifier is rule-based, not a trained AI model. The forecast is a historical-average baseline, not financial advice.

## Build
Requirements: CMake 3.20+, C++20 compiler, SQLite3 development package, and internet access for CMake FetchContent dependencies.

```sh
cmake -S . -B build
cmake --build build -j
./build/finance_manager
```

Open http://localhost:8080.

Environment variables:
- `PORT`: HTTP port (default 8080)
- `FINANCE_DB`: SQLite path (default data/finance.db)

## API
- GET `/api/health`
- GET `/api/transactions`
- POST `/api/transactions` JSON: `{"description":"Groceries","amount":25.5,"type":"expense","category":"","date":"2026-11-30"}`
- DELETE `/api/transactions/{id}`
- GET `/api/summary`
- GET `/api/insights`
- GET `/api/classify?description=coffee`

This starter is intended for local development. Add authentication, authorization, CSRF protections, rate limiting, and deployment-specific security before exposing it publicly. Review licenses of dependencies before redistribution.
