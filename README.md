# Лабораторные по ОС и UNIX

## UNIX

### 1. Скрипт сборки (`unix/lab1`)

Из корня репозитория в Ubuntu или WSL:

```sh
sh unix/lab1/build.sh unix/lab1/hello.c
./unix/lab1/hello
```

Укажите имя результата в отдельном комментарии `// Output: hello`. Скрипт
собирает `.c` через `cc`, а `.cpp`, `.cc` и `.cxx` через `c++` (пакет
`build-essential`). Промежуточные файлы остаются во временном каталоге, а готовый
файл появляется рядом с исходником. Для остановки сборки нажмите `Ctrl+C`.

Коды завершения: `0` — успех, `2` — неверный исходник, `3` — неверный `Output`,
`4` — ошибка создания временного каталога, `5` — ошибка компилятора, `6` — ошибка
переноса результата, `7` — ошибка очистки. При прерывании код равен `128 + номер сигнала`.
Проверка ошибок — в [README первой лабы](unix/lab1/README.md).

### 2. Конкурентный контейнер (`unix/lab2`)

Из корня репозитория в PowerShell с запущенным Docker Desktop:

```powershell
docker compose -f unix/lab2/compose.yaml up -d --build --scale worker=1
docker compose -f unix/lab2/compose.yaml logs --tail 4 worker
```

В журнале чередуются `created` и `removed`. Воркер выбирает первое свободное имя
под `flock`, пишет в файл свой UUID и порядковый номер, а через секунду удаляет его.
Команды для **10 и 50 контейнеров** и остановки — в [README второй лабы](unix/lab2/README.md).

### 3. Жёсткие ссылки (`unix/lab3`)

Из корня репозитория в Ubuntu или WSL:

```sh
make -C unix/lab3
demo=$(mktemp -d)
printf 'same content\n' > "$demo/first"
cp "$demo/first" "$demo/second"
./unix/lab3/dedup "$demo"
ls -li "$demo/first" "$demo/second"
```

Программа ищет дубли по хешу, сверяет содержимое побайтово и заменяет совпадения
жёсткими ссылками. У `first` и `second` появится общий inode. Проверка повторного
запуска и очистка — в [README третьей лабы](unix/lab3/README.md).

### 4. Горизонтально масштабируемый сервис (`unix/lab4`)

Из корня репозитория в PowerShell с запущенным Docker Desktop:

```powershell
docker compose -f unix/lab4/compose.yaml up -d --build --scale worker=3
Invoke-RestMethod -Uri http://127.0.0.1:8084/sha256 -Method Post -ContentType 'text/plain' -Body 'hello'
```

HTTP-сервис отправляет запрос через RabbitMQ свободному воркеру. В ответе —
SHA-256 и имя реплики, которая его посчитала. Проверка распределения запросов
и масштабирование до пяти воркеров — в [README четвёртой лабы](unix/lab4/README.md).

### 5. Имитатор `/dev/zero` (`unix/lab5`)

Из корня репозитория в Linux с заголовками запущенного ядра:

```sh
make -C unix/lab5 W=1 KCFLAGS=-Werror
sudo insmod unix/lab5/tsuzero.ko
sudo dd if=/dev/tsuzero iflag=direct bs=64K count=1 status=none | cmp -n 65536 - /dev/zero
sudo rmmod tsuzero
```

Модуль создаёт блочное устройство только для чтения. `cmp` сравнивает прочитанные
байты с `/dev/zero` и молчит при совпадении. Проверка режима чтения и очистка —
в [README пятой лабы](unix/lab5/README.md).

## ОС

### 1. Мониторы

Поставщик отправляет пять событий с интервалом в секунду. Потребитель получает их через монитор.

```sh
g++ -std=c++17 -pthread lab1/main.cpp -o monitor.exe
./monitor.exe
```

### 2. TCP и сигналы (Linux / WSL)

```sh
g++ -std=c++17 lab2/main.cpp -o lab2/server
./lab2/server
```

Сервер слушает `127.0.0.1:8080`. В другом терминале отправьте `kill -HUP PID`, подставив PID из вывода сервера.

### 3. Модуль ядра Linux

Нужны заголовки запущенного ядра Linux. `/proc/tsulab` показывает время работы системы в секундах.

```sh
make -C lab3
sudo insmod lab3/tsulab.ko
cat /proc/tsulab
sudo rmmod tsulab
sudo dmesg | grep -F 'Tomsk State University' | tail -n 2
```

### 4. Очередь работ ядра Linux

Модуль ставит в очередь шесть работ. При выгрузке очередь дорабатывает до конца.

```sh
make -C lab4
sudo insmod lab4/tsulab_workqueue.ko
sudo rmmod tsulab_workqueue
sudo dmesg | grep -F 'tsulab_workqueue:'
```
