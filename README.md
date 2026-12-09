# Petty Notes (`petty_plusik`) — Высокопроизводительный C++20 Backend для заметок и задач

> **Фронтенд проекта:** [Ссылка на репозиторий фронтенда](#) *(https://github.com/ldskpr3st1g3/todo_list_cpp_front)*  
> Веб-интерфейс для данного проекта был сгенерирован с применением современных инструментов ИИ-ассистированной разработки исключительно для наглядной визуальной демонстрации возможностей REST API. Весь бэкенд, архитектура, работа с базой данных, безопасность и инфраструктура написаны мной на **C++20**.

---

## О проекте

**Petty Notes** — это асинхронный REST API сервис для управления персональными и совместными заметками/задачами с ролевой моделью доступа (RBAC), полноценной JWT-аутентификацией и ротацией refresh-токенов. Проект построен на современном стеке **C++20** поверх фреймворка **Drogon** с использованием корутин (`drogon::Task`, `co_await`), неблокирующего ввода-вывода и пула потоков для CPU-интенсивных операций.

---

## Ключевые архитектурные и технические решения

### 1. Полная асинхронность на C++20 Coroutines
- Все контроллеры, HTTP-фильтры, сервисы и репозитории работают на корутинах `drogon::Task<T>` (`co_await` / `co_return`).
- Запросы к PostgreSQL выполняются асинхронно через `CoroMapper` и `execSqlCoro`, а создание заметки со связью владельца обёрнуто в асинхронную транзакцию (`newTransactionCoro()`).

### 2. Неблокирующий крипто-пул (`CpuThreadPool` + `PoolAwaiter`)
- Хэширование и верификация паролей — тяжёлые CPU/memory-bound операции, которые нельзя выполнять в основном `EventLoop` веб-сервера.
- Для этого я реализовал собственный `CpuThreadPool` (`src/concurrency/CpuThreadPool.*`) и кастомный C++20 awaiter `run_in_pool` (`src/concurrency/PoolAwaiter.h`): задача уходит в фоновый поток пула, а после завершения корутина безопасно возобновляется ровно в том `trantor::EventLoop`, из которого была вызвана.

### 3. Безопасность и аутентификация
- **Хэширование паролей (`libsodium`)**: используется `crypto_pwhash_str` (Argon2id) с принудительной очисткой временных буферов в памяти через `sodium_memzero` (`src/utils/SodiumHasher.h`).
- **Access & Refresh токены**:
  - Короткоживущие **JWT** (HS256, `jwt-cpp`, 15 минут) с проверкой подписи и издателя (`issuer: "DEFECT"`) в `AuthFilter`.
  - Криптостойкие **Refresh-токены** длиной 128 hex-символов (64 случайных байта из `randombytes_buf`), хранящиеся в PostgreSQL (`refresh_tokens`, срок жизни 30 дней) с поддержкой **ротации** при обновлении и отзыва всех сессий (`SignOutFromAllDevices`).

### 4. Слоистая архитектура (Clean Layered Architecture)
Проект строго разделён на независимые слои:
- **Controllers** (`src/controllers/`) — маршрутизация и маппинг HTTP-ответов (`UserController`, `NoteController`).
- **Filters** (`src/filters/`) — цепочки middleware:
  - `JsonParserFilter` — проверка валидности JSON-тела запроса;
  - `AuthFilter` — валидация Bearer JWT и прокидывание `sub` (ID пользователя) в атрибуты запроса;
  - `AccessFilter` — проверка прав пользователя на конкретную заметку и прокидывание роли в атрибуты запроса.
- **Services & Drogon Plugins** (`src/services/`, `src/plugins/`) — бизнес-логика, зарегистрированная как плагины Drogon с управлением зависимостями (`TokenServicePlugin`, `UserServicePlugin`, `NoteServicePlugin`).
- **Repositories** (`src/repositories/`) — абстракция над БД (`BasicRepository` + специализированные `UserRepository`, `NoteRepository`, `RefreshRepository`).
- **DTO & Validation** (`src/dto/`, `src/utils/JsonValidate.h`) — типизированная вариативная (variadic templates) валидация входящего JSON (`required`, `optional`, `optionalNotEmpty`) и единый формат ответов (`ResponseBuilder`).

### 5. Ролевая модель доступа (RBAC)
В таблице `users_notes` на уровне PostgreSQL (`CHECK`-ограничение) закреплены три роли для каждой заметки:
- `owner` — полный доступ: чтение, редактирование, удаление заметки, выдача ролей другим пользователям по логину;
- `editor` — чтение и редактирование содержимого/заголовка;
- `reader` — только чтение.

### 6. Наблюдаемость, Docker и CI/CD
- **Метрики и логи**: подключены `drogon::plugin::PromExporter` (`/metrics` для Prometheus) и `drogon::plugin::AccessLogger` (`access.log`).
- **Multi-stage Docker-сборка** (`docker/Dockerfile`): сборка `jsoncpp`, `drogon` и приложения в builder-образе и перенос только бинарника и runtime-библиотек в лёгкий образ Ubuntu 24.04.
- **Интеграционные тесты и CI**: автотесты на Python (`pytest`, `requests`, `psycopg2-binary` в `tests/test_general.py`), запускаемые через `docker-compose.yml` и GitHub Actions (`.github/workflows/ci.yml`).

---

## Стек технологий

| Компонент | Технология |
|---|---|
| Язык | C++20 (`CMAKE_CXX_STANDARD 20`) |
| Веб-фреймворк | Drogon (HTTP, Coroutines, ORM `CoroMapper`) |
| База данных | PostgreSQL 17 |
| Криптография | Libsodium (`crypto_pwhash`, `randombytes_buf`) |
| Токены | `jwt-cpp` (v0.7.0, HS256) |
| Сборка | CMake, GCC/Clang, Multi-stage Docker |
| Тестирование | Python 3.11 + `pytest` + `requests` + `psycopg2` |
| Мониторинг | Prometheus Exporter (`/metrics`), AccessLogger |

---

## API Эндпоинты

### Пользователи и авторизация (`/api/v1/users`)
| Метод | Путь | Фильтры | Описание |
|---|---|---|---|
| `POST` | `/api/v1/users/register` | `JsonParserFilter` | Регистрация (`email`, `login`, `password`) |
| `POST` | `/api/v1/users/login` | `JsonParserFilter` | Вход (`email`, `password`) → `access_token`, `refresh_token` |
| `POST` | `/api/v1/users/refresh` | `JsonParserFilter` | Ротация токенов по `refresh_token` |
| `GET` | `/api/v1/users/me` | `AuthFilter` | Получение профиля текущего пользователя |
| `PATCH` | `/api/v1/users/me/public` | `AuthFilter`, `JsonParserFilter` | Обновление публичных данных (`username`, `phone`, `age`) |
| `PATCH` | `/api/v1/users/me/private` | `AuthFilter`, `JsonParserFilter` | Смена `login`, `email`, `new_password` (требует текущий `password`) |
| `PATCH` | `/api/v1/users/me/logout` | `AuthFilter` | Отзыв всех refresh-токенов (выход со всех устройств) |

### Заметки и права доступа (`/api/v1/notes`)
| Метод | Путь | Фильтры | Описание |
|---|---|---|---|
| `GET` | `/api/v1/notes` | `AuthFilter` | Список заметок пользователя (`id`, `title`, сортировка по `updated_at desc`) |
| `POST` | `/api/v1/notes` | `AuthFilter`, `JsonParserFilter` | Создание заметки (`title`, опционально `content`) |
| `GET` | `/api/v1/notes/{id}` | `AuthFilter`, `AccessFilter` | Получение заметки и текущей роли пользователя |
| `PATCH` | `/api/v1/notes/{id}` | `AuthFilter`, `AccessFilter`, `JsonParserFilter` | Редактирование заметки (`owner`, `editor`) |
| `DELETE` | `/api/v1/notes/{id}` | `AuthFilter`, `AccessFilter` | Удаление заметки (`owner`) |
| `POST` | `/api/v1/notes/roles/{id}` | `AuthFilter`, `AccessFilter`, `JsonParserFilter` | Выдача/изменение роли пользователю по `login` (`owner`) |

---

## Структура проекта

```text
todo_list_cpp/
├── config/                 # Конфигурация Drogon и JWT (config.json, config.yaml)
├── db/
│   └── init.sql            # Схема PostgreSQL (users, notes, users_notes, refresh_tokens)
├── docker/                 # Multi-stage Dockerfile, base и CI образы
├── src/
│   ├── concurrency/        # CpuThreadPool и C++20 PoolAwaiter
│   ├── controllers/        # HTTP-контроллеры (UserController, NoteController)
│   ├── dto/                # Data Transfer Objects (UserDto, NoteDto)
│   ├── filters/            # AuthFilter, AccessFilter, JsonParserFilter
│   ├── models/             # ORM-модели Drogon
│   ├── plugins/            # Плагины сервисов для DI в Drogon
│   ├── repositories/       # Слой доступа к PostgreSQL
│   ├── services/           # Бизнес-логика (User, Note, Token)
│   ├── utils/              # JsonValidate, ResponseBuilder, SodiumHasher, Logger
│   └── main.cc             # Точка входа
├── tests/                  # Интеграционные pytest-тесты API и БД
├── CMakeLists.txt
└── docker-compose.yml
```

---

## Быстрый запуск (Docker Compose)

1. Клонируй репозиторий и перейди в папку проекта:
   ```bash
   cd todo_list_cpp
   ```
2. Подними базу данных и C++-сервер:
   ```bash
   sudo docker compose up -d db app
   ```
3. Просмотр логов сервера в реальном времени:
   ```bash
   sudo docker compose logs -f app
   ```
4. Запуск интеграционных тестов:
   ```bash
   sudo docker compose up --abort-on-container-exit tests
   ```

После запуска API доступно на `http://localhost:8080`, а Prometheus-метрики — на `http://localhost:8080/metrics`.
