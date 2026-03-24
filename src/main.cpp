#include <Arduino.h>            // Основне ядро для роботи з ESP32
#include <WiFi.h>               // Бібліотека для підключення до Wi-Fi
#include <WiFiClientSecure.h>    // Для захищеного з'єднання з серверами Telegram (SSL)
#include <UniversalTelegramBot.h> // Бібліотека для роботи з API Телеграм
#include <ArduinoJson.h>        // Потрібна для обробки даних від Телеграм
#include "secrets.h"            // Підключаємо твої паролі та токени з окремого файлу

// Визначаємо піни (номери ніжок на платі)
const int RELAY_PIN = 26;       // Пін для реле (керує воротами)
const int LED_PIN = 2;          // Вбудований синій світлодіод ESP32

WiFiClientSecure client;        // Створюємо "клієнт" для інтернету
UniversalTelegramBot bot(BOT_TOKEN, client); // Створюємо об'єкт "бот"

unsigned long lastTimeBotRan;    // Змінна для відліку часу між перевірками повідомлень
const int BOT_SCAN_DELAY = 1000; // Пауза між запитами до Телеграм (1 секунда)

// --- ФУНКЦІЯ ОБРОБКИ ПОВІДОМЛЕНЬ ---
void handleNewMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) { // Проходимо по кожному новому повідомленню
    String chat_id = String(bot.messages[i].chat_id); // Отримуємо ID того, хто написав
    
    // Перевірка на "свого": якщо ID не збігається з CHAT_ID із secrets.h
    if (chat_id != CHAT_ID) {
      bot.sendMessage(chat_id, "Доступ обмежено!", ""); // Відшиваємо чужого
      continue; // Переходимо до наступного повідомлення, ігноруючи це
    }

    String text = bot.messages[i].text; // Отримуємо текст повідомлення

    if (text == "/start") {
      bot.sendMessage(chat_id, "Вітаю! Я чекаю на команду /open", "");
    }

    // Логіка відкриття воріт
    if (text == "/open") {
      digitalWrite(RELAY_PIN, HIGH); // Подаємо струм на реле (замикаємо контакти воріт)
      digitalWrite(LED_PIN, HIGH);    // Вмикаємо діод для візуального контролю
      delay(1000);                   // Тримаємо "кнопку" натиснутою 1 секунду
      digitalWrite(RELAY_PIN, LOW);  // Розмикаємо реле
      digitalWrite(LED_PIN, LOW);     // Вимикаємо діод
      bot.sendMessage(chat_id, "✅ Ворота активовано!", ""); // Звіт у Телеграм
    }
  }
}

// --- НАЛАШТУВАННЯ (запускається один раз) ---
void setup() {
  Serial.begin(115200);           // Запуск монітора порту для відладки
  pinMode(RELAY_PIN, OUTPUT);     // Налаштовуємо пін реле як вихід
  pinMode(LED_PIN, OUTPUT);       // Налаштовуємо пін діода як вихід
  digitalWrite(RELAY_PIN, LOW);   // Відразу вимикаємо реле (про всяк випадок)

  WiFi.begin(WIFI_SSID, WIFI_PASS); // Пробуємо підключитись до роутера
  client.setInsecure();           // Кажемо ESP32 не перевіряти сертифікати (пришвидшує роботу)

  // Поки Wi-Fi не підключено — малюємо крапки в консолі
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!"); // Успіх!
}

// --- ОСНОВНИЙ ЦИКЛ (працює постійно) ---
void loop() {
  // Перевіряємо, чи пройшла 1 секунда з останнього запиту
  if (millis() > lastTimeBotRan + BOT_SCAN_DELAY) {
    // Питаємо у Телеграм: "Є щось новеньке?"
    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    
    // Якщо є повідомлення — відправляємо їх в обробку
    while(numNewMessages) {
      handleNewMessages(numNewMessages);
      numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    }
    lastTimeBotRan = millis(); // Оновлюємо таймер останньої перевірки
  }
}
