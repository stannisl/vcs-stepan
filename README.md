# vcs-stepan

Учебная локальная система контроля версий на C++17.

## Сборка

```bash
make
```

Бинарник: `bin/vcs`

## Использование

```bash
./bin/vcs init
./bin/vcs add src/main.cpp
./bin/vcs commit -m "Initial commit"
./bin/vcs status
./bin/vcs log
./bin/vcs branch
./bin/vcs branch feature
./bin/vcs checkout feature
./bin/vcs diff <hash1> <hash2>
```
