# CentreFormation project rules

These rules apply to the complete repository.

## Technology and scope

- Keep the application on Qt 6.11.2, Qt Widgets, C++17, CMake, MinGW 64-bit, Qt SQL, Oracle AI Database 26ai Free, and QOCI.
- The only business modules are `Cours` and `Salles`.
- Keep the implementation understandable and demonstrable by a second-year university student.
- Do not introduce an ORM, web backend, REST API, Docker, Python, Node.js, microservices, or unnecessary external dependencies.

## Database rules

- Use exactly one shared Oracle connection, created by `DatabaseConnection`.
- Connection parameters are `localhost`, port `1521`, service `FREEPDB1`, and user `training_center`.
- Read the Oracle password from `TRAINING_CENTER_DB_PASSWORD`. Never hard-code, log, document, or commit it.
- Put application SQL only in non-GUI C++ entity/business classes such as `Cours` and `Salle`.
- Never put SQL in a button handler or `.ui`-related class.
- Use `QSqlQuery::prepare()` and `bindValue()` for every user-supplied value.
- Never concatenate raw user input into SQL. Map dynamic sort choices through a strict whitelist.
- Preserve the `SALLE 1 -> N COURS` foreign-key relationship and never cascade-delete courses when deleting a room.
- Validate data in C++ and with Oracle constraints where possible.

## Application architecture

- Keep `MainWindow` limited to navigation and high-level coordination.
- Keep connection code in `database/`, business/database code in `entities/`, PDF code in `services/`, SQL scripts in `sql/`, and design documentation in `docs/`.
- Prefer `QMainWindow` with `QStackedWidget` or `QTabWidget` over many dialogs.
- Use `QTableView` for lists.
- PDF is the only document-generation format. Do not add Word, Excel, or CSV export.
- Refresh tables, room selectors, and affected statistics after every successful committed CRUD operation.

## Required behavior

- Implement complete CRUD for both modules.
- Implement combined multicriteria search and ascending/descending sorting with at least three criteria per module.
- Implement graphical Oracle-backed statistics that refresh after database changes.
- Implement professional PDF reports with `QPdfWriter` and `QPainter`.
- Reject scheduling conflicts, rooms with insufficient capacity, and rooms in `MAINTENANCE` or `INACTIVE` status.
- Show clear user-facing validation and database errors; keep technical details in diagnostic logging.

## Workflow

- Work phase by phase and do not start the next phase until the current phase builds successfully.
- Preserve existing working code and do not rewrite unrelated files.
- Build and report verification after each major phase.
- Use small logical Git commits. Do not push unless the user explicitly asks.
- Ignore build output, Qt Creator user settings, and local secret configuration.

