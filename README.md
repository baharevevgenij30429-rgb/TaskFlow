# TaskFlow

TaskFlow — настольный планировщик задач на C++17 и Qt 6 Widgets. Задачи хранятся локально в SQLite.

- Создание, редактирование и удаление задач. Для задач можно указать приоритет и срок.
- Фильтры по статусу и сортировка по ID, приоритету или сроку.
- Сводка по всем, активным, выполненным и просроченным задачам.

## Сборка и запуск в Windows

Понадобятся Qt 6 с модулем Widgets, CMake 3.21 или новее и компилятор с поддержкой C++17, совместимый с установленной сборкой Qt. Исходники SQLite уже входят в проект.

В Qt Creator откройте `CMakeLists.txt`, выберите комплект Desktop Qt 6 и нажмите **Run**.

Пример сборки из PowerShell с Qt 6.12.1 и MinGW. Укажите свои пути к Qt, CMake и MinGW в первой строке.

```powershell
$env:Path = "C:\Qt\6.12.1\mingw_64\bin;C:\Qt\Tools\CMake_64\bin;C:\Qt\Tools\mingw1510_64\bin;$env:Path"
qt-cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
.\build\TaskFlow.exe
```

При первом запуске приложение создаёт `tasks.db` в своём каталоге данных пользователя. Для отдельной базы передайте путь при запуске.

```powershell
.\build\TaskFlow.exe --database .\tasks.db
```
