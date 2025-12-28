# Лабораторные работы по курсу «Информационный поиск»

## Запуск

Убедитесь, что у вас установлен MongoDB и менеджер пакетов vcpkg.

Запустите базу данных:
```
docker-compose up -d
```

Запустите краулер для наполнения базы:

```
python crawler.py
```

Сборка поискового движка

```
mkdir build && cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=[путь_к_vcpkg]/scripts/buildsystems/vcpkg.cmake
cmake --build .
```
Запуск
```
./lab
```