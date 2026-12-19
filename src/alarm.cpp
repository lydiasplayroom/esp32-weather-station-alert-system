#include "alarm.h"
#include "hardware.h"
#include "config.h"
#include "secrets.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ESP_Mail_Client.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/queue.h>

// ====================
// Alarm Ayarları
// ====================

const float TEMP_THRESHOLD = 30.0;
const float HUMIDITY_THRESHOLD = 40.0;

const float TEMP_HYSTERESIS = 1.0;
const float HUMIDITY_HYSTERESIS = 2.0;

const unsigned long TELEGRAM_COOLDOWN = 2UL * 60UL * 1000UL;
const unsigned long EMAIL_COOLDOWN = 2UL * 60UL * 1000UL;


// ====================
// Alarm Değişkenleri
// ====================

bool alarmActive = false;

bool tempAlarmActive = false;
bool humidityAlarmActive = false;

unsigned long lastNotificationTime = 0;
bool notificationQueued = false;

// Kuyrukta taşınacak alarm bilgileri
struct NotificationData {
    float temperature;
    float humidity;
};

// FreeRTOS kuyruk ve görev tanımları
QueueHandle_t notificationQueue = nullptr;
TaskHandle_t notificationTaskHandle = nullptr;

// Fonksiyonların ön tanımları
bool sendTelegramAlert(float temperature, float humidity);
bool sendEmailAlert(float temperature, float humidity);
void notificationTask(void* parameter);

// ====================
// Telegram
// ====================

WiFiClientSecure telegramClient;
UniversalTelegramBot telegramBot(TELEGRAM_BOT_TOKEN, telegramClient);


// ====================
// E-mail
// ====================

SMTPSession smtp;
void notificationTask(void* parameter)
{
    NotificationData data;

    for (;;)
    {
        // Kuyruğa yeni veri gelene kadar bekle
        if (xQueueReceive(
                notificationQueue,
                &data,
                portMAX_DELAY) == pdTRUE)
        {
            if (WiFi.status() != WL_CONNECTED)
            {
                Serial.println(
                    "Notification skipped: Wi-Fi unavailable."
                );
                continue;
            }

            Serial.println("Notification task started.");

            // Telegram bildirimi
            bool telegramSuccess = sendTelegramAlert(
                data.temperature,
                data.humidity
            );

            // E-posta bildirimi
            bool emailSuccess = sendEmailAlert(
                data.temperature,
                data.humidity
            );

            Serial.printf(
                "Notification results: Telegram=%s, Email=%s\n",
                telegramSuccess ? "OK" : "FAILED",
                emailSuccess ? "OK" : "FAILED"
            );

            Serial.println("Notification task completed.");
        }
    }
}


// ====================
// Alarm Başlatma
// ====================

void alarmInit()
{
    alarmActive = false;
    tempAlarmActive = false;
    humidityAlarmActive = false;

    lastNotificationTime = 0;
    notificationQueued = false;

    telegramClient.setInsecure();

    // En fazla bir bekleyen bildirim tut
    notificationQueue = xQueueCreate(
        1,
        sizeof(NotificationData)
    );

    if (notificationQueue == nullptr)
    {
        Serial.println("ERROR: Queue creation failed.");
        return;
    }

    // Bildirim görevini oluştur
    BaseType_t result = xTaskCreate(
        notificationTask,
        "NotificationTask",
        16384,
        nullptr,
        1,
        &notificationTaskHandle
    );

    if (result != pdPASS)
    {
        Serial.println("ERROR: Task creation failed.");

        vQueueDelete(notificationQueue);
        notificationQueue = nullptr;
        return;
    }

    Serial.println("Notification task created.");
    Serial.println("Alarm module initialized.");
}


// ====================
// Telegram Bildirimi
// ====================

bool sendTelegramAlert(float temperature, float humidity)
{
    String message = "⚠️ ALARM!\n\n";
    message += "Sıcaklık: ";
    message += String(temperature, 1);
    message += " °C\n";

    message += "Nem: ";
    message += String(humidity, 1);
    message += " %\n";

    if (temperature > TEMP_THRESHOLD)
    {
        message += "\nSıcaklık eşik değerini aştı.";
    }

    if (humidity < HUMIDITY_THRESHOLD)
    {
        message += "\nNem eşik değerinin altına düştü.";
    }

    bool result = telegramBot.sendMessage(
        TELEGRAM_CHAT_ID,
        message,
        ""
    );

    if (result)
    {
        Serial.println("Telegram alert sent.");
        return true;
    }
    else
    {
        Serial.println("Telegram alert failed.");
        return false;
    }
}


// ====================
// E-mail Bildirimi
// ====================

bool sendEmailAlert(float temperature, float humidity)
{
    ESP_Mail_Session session;
    SMTP_Message message;

    // SMTP sunucu bilgileri
    session.server.host_name = SMTP_HOST;
    session.server.port = SMTP_PORT;

    // Gönderen hesap
    session.login.email = SMTP_EMAIL;
    session.login.password = SMTP_PASSWORD;

    // E-mail başlığı
    message.sender.name = "ESP32 Hava İstasyonu";
    message.sender.email = SMTP_EMAIL;

    message.subject = "ESP32 Alarm Uyarısı";

    // Alıcı
    message.addRecipient("Proje Kullanıcısı", EMAIL_RECIPIENT);

    // Mail içeriği
    String body = "ESP32 Hava İstasyonu Alarmı\n\n";

    body += "Sıcaklık: ";
    body += String(temperature, 1);
    body += " °C\n";

    body += "Nem: ";
    body += String(humidity, 1);
    body += " %\n\n";

    if (temperature > TEMP_THRESHOLD)
    {
        body += "Uyarı: Sıcaklık 30 °C sınırını aştı.\n";
    }

    if (humidity < HUMIDITY_THRESHOLD)
    {
        body += "Uyarı: Nem %40 sınırının altına düştü.\n";
    }

    message.text.content = body.c_str();

    if (!smtp.connect(&session))
    {
        Serial.println("SMTP connection failed.");
        return false;
    }

    if (!MailClient.sendMail(&smtp, &message))
    {
        Serial.print("Email sending failed: ");
        Serial.println(smtp.errorReason());
        smtp.closeSession();
        return false;
    }
    else
    {
        Serial.println("Email alert sent.");
        smtp.closeSession();
        return true;
    }


}


// ====================
// Alarm Kontrolü
// ====================

void checkAlarm(float temperature, float humidity)
{
    // Sıcaklık histerezis kontrolü
    if (!tempAlarmActive && temperature > TEMP_THRESHOLD)
    {
        tempAlarmActive = true;
    }
    else if (tempAlarmActive &&
             temperature < TEMP_THRESHOLD - TEMP_HYSTERESIS)
    {
        tempAlarmActive = false;
    }

    // Nem histerezis kontrolü
    if (!humidityAlarmActive && humidity < HUMIDITY_THRESHOLD)
    {
        humidityAlarmActive = true;
    }
    else if (humidityAlarmActive &&
             humidity > HUMIDITY_THRESHOLD + HUMIDITY_HYSTERESIS)
    {
        humidityAlarmActive = false;
    }

    bool previousAlarmActive = alarmActive;

    alarmActive = tempAlarmActive || humidityAlarmActive;

    bool newAlarmEvent =
        !previousAlarmActive && alarmActive;

    // Yeni alarm başladı
    if (newAlarmEvent)
    {
        Serial.println("New alarm event.");

        notificationQueued = false;

        buzzerOn();
    }

    // Alarm sona erdi
    if (previousAlarmActive && !alarmActive)
    {
        buzzerOff();

        Serial.println("Alarm condition cleared.");
    }

    // Alarm aktif değilse bildirim gönderme
    if (!alarmActive)
    {
        return;
    }

    // Kuyruk oluşturulamadıysa veya Wi-Fi yoksa bekle
    if (notificationQueue == nullptr ||
        WiFi.status() != WL_CONNECTED)
    {
        return;
    }

    unsigned long currentTime = millis();

    // Bildirim zamanı geldi mi?
    if (!notificationQueued ||
        currentTime - lastNotificationTime >= TELEGRAM_COOLDOWN)
    {
        NotificationData data;

        data.temperature = temperature;
        data.humidity = humidity;

        // Kuyruğa ekle, ana döngüyü bekletme
        if (xQueueSend(notificationQueue, &data, 0) == pdTRUE)
        {
            lastNotificationTime = currentTime;
            notificationQueued = true;

            Serial.println("Alarm notification queued.");
        }
    }
}
    

bool isAlarmActive()
{
    return alarmActive;
}
