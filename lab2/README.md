Sequence of used commands:

first terminal: 
  ./server
second terminal:
  echo "Message from the first user" | nc localhost 8087
third terminal:
  echo "Message from the second user" | nc localhost 8087
  kill -HUP текущий_PID
second terminal:
  Ctrl+C

Server output:
Сервер запущен на порту 8087 PID: 8283
[СЕТЬ] Новое подключение от 127.0.0.1:38348 (fd=4)
[СЕТЬ] Соединение принято
[СЕТЬ] Получено 28 байт данных.
[СЕТЬ] Новое подключение от 127.0.0.1:48874 (fd=5)
[СЕТЬ] Новое подключение от 127.0.0.1:48874 (fd=5). Сразу закрываем, т.к. уже есть обрабатываемое подключение
[СИГНАЛ] Получен SIGHUP
[СЕТЬ] Клиент закрыл соединение (fd=4).
