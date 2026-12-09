#include "alarm.h"
#include "hardware.h"
#include "config.h"
#include "secrets.h"

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <ESP_Mail_Client.h>

// ====================
// Alarm Ayarları
// ====================

const float TEMP_THRESHOLD = 30.0;
const float HUMIDITY_THRESHOLD = 40.0;

const unsigned long ALARM_COOLDOWN = 5UL * 60UL * 1000UL;


// ====================
// Alarm Değişkenleri
// ====================

bool alarmActive = false;
unsigned long lastAlarmTime = 0;


// ====================
// Telegram
// ====================

WiFiClientSecure telegramClient;
UniversalTelegramBot telegramBot(TELEGRAM_BOT_TOKEN, telegramClient);


// ====================
// E-mail
// ====================

SMTPSession smtp;


// ====================
// Alarm Başlatma
// ====================

void alarmInit()
{
    alarmActive = false;
    lastAlarmTime = 0;

    // Telegram için SSL
    telegramClient.setInsecure();

    Serial.println("Alarm module initialized.");
}


// ====================
// Telegram Bildirimi
// ====================

void sendTelegramAlert(float temperature, float humidity)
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
    }
    else
    {
        Serial.println("Telegram alert failed.");
    }
}


// ====================
// E-mail Bildirimi
// ====================

void sendEmailAlert(float temperature, float humidity)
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
        return;
    }

    if (!MailClient.sendMail(&smtp, &message))
    {
        Serial.print("Email sending failed: ");
        Serial.println(smtp.errorReason());
    }
    else
    {
        Serial.println("Email alert sent.");
    }

    smtp.closeSession();
}


// ====================
// Alarm Kontrolü
// ====================

void checkAlarm(float temperature, float humidity)
{
    bool thresholdExceeded =
        (temperature > TEMP_THRESHOLD) ||
        (humidity < HUMIDITY_THRESHOLD);

    // Alarm koşulu yoksa
    if (!thresholdExceeded)
    {
        if (alarmActive)
        {
            alarmActive = false;

            // Buzzer kapat
            buzzerOff();

            Serial.println("Alarm condition cleared.");
        }

        return;
    }


    // Alarm koşulu varsa
    alarmActive = true;

    // Buzzer açık
    buzzerOn();


    // Cooldown kontrolü
    unsigned long currentTime = millis();

    if (lastAlarmTime == 0 ||
        currentTime - lastAlarmTime >= ALARM_COOLDOWN)
    {
        Serial.println("Alarm triggered.");

        // Telegram
        sendTelegramAlert(temperature, humidity);

        // E-mail
        sendEmailAlert(temperature, humidity);

        // Son bildirim zamanı
        lastAlarmTime = currentTime;
    }
}


// ====================
// Alarm Durumu
// ====================

bool isAlarmActive()
{
    return alarmActive;
}