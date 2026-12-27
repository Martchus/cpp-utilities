---
name: qml-coding-practices
description: |
  Coding practices for the QML code in my projects.
triggers:
  - qtutilities
  - syncthingtray
  - passwordmanager
  - pianobooster-ng
---

# QML coding practices
Follow these coding practices when writing code for my projects:

* Ensure that there are **no QML linter warnings**.
* Use **Template literals** instead of chaining multiple `+` operations.
* Use **Optional chaining** (`?.`) and **Nullish coalescing operator** (`??`)
  where it makes sense to avoid cumbersome conditions/repetitions.
* Use **modern QML and Qt Quick features**. Most projects need at least Qt 6.10
  for the Qt Quick GUI anyway. You may also propose features that are only
  present in newer versions of Qt; it might make sense to bump the minimum
  required version then.
* Create **new QML files as needed**, e.g. when adding a new dialog. Avoid
  adding too much to the same QML file. Avoid repeating the same patterns.
* **Keep business logic in C++.** Do not hesitate to create a new C++ function
  to implement non-trivial logic. Only use QML functions when directly
  interacting with QML/UI objects.
* Use **`QML_SINGLETON`** as needed to pass objects from C++ avoiding
  unqualified access to context properties. Use
  `static create(QQmlEngine *qmlEngine, QJSEngine *)` to pass objects that are
  instantiated by C++ to QML. Make sure the C++ class does *not* have a default
  constructor for this to be effective.
