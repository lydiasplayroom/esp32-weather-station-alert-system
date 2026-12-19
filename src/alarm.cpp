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

const float TEMP_HYSTERESIS = 1.0;
const float HUMIDITY_HYSTERESIS = 2.0;

const unsigned long TELEGRAM_COOLDOWN = 5UL * 60UL * 1000UL;
const unsigned long EMAIL_COOLDOWN = 5UL * 60UL * 1000UL;


// ====================
// Alarm Değişkenleri
// ====================

bool alarmActive = false;

bool tempAlarmActive = false;
bool humidityAlarmActive = false;

unsigned long lastTelegramTime = 0;
unsigned long lastEmailTime = 0;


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

    tempAlarmActive = false;
    humidityAlarmActive = false;

    lastTelegramTime = 0;
    lastEmailTime = 0;

    // Telegram için SSL
    telegramClient.setInsecure();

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
    // ====================
    // Sıcaklık alarmını kontrol et
    // ====================

    if (!tempAlarmActive && temperature > TEMP_THRESHOLD)
    {
        tempAlarmActive = true;
    }
    else if (tempAlarmActive &&
             temperature < TEMP_THRESHOLD - TEMP_HYSTERESIS)
    {
        tempAlarmActive = false;
    }


    // ====================
    // Nem alarmını kontrol et
    // ====================

    if (!humidityAlarmActive && humidity < HUMIDITY_THRESHOLD)
    {
        humidityAlarmActive = true;
    }
    else if (humidityAlarmActive &&
             humidity > HUMIDITY_THRESHOLD + HUMIDITY_HYSTERESIS)
    {
        humidityAlarmActive = false;
    }


    // ====================
    // Genel alarm durumunu belirle
    // ====================

    bool previousAlarmActive = alarmActive;

    alarmActive = tempAlarmActive || humidityAlarmActive;


    // ====================
    // Yeni alarm olayı mı?
    // ====================

    bool newAlarmEvent =
        !previousAlarmActive && alarmActive;


    // ====================
    // Alarm yeni başladı
    // ====================

    if (newAlarmEvent)
    {
        Serial.println("New alarm event.");

        // Yeni alarm olayı başladığı için
        // iki bildirim kanalının cooldown'unu sıfırla
        lastTelegramTime = 0;
        lastEmailTime = 0;

        buzzerOn();
    }


    // ====================
    // Alarm sona erdi
    // ====================

    if (previousAlarmActive && !alarmActive)
    {
        buzzerOff();

        Serial.println("Alarm condition cleared.");
    }


    // ====================
    // Alarm aktifse bildirimleri kontrol et
    // ====================

    if (alarmActive)
    {
        unsigned long currentTime = millis();


        // ====================
        // Telegram
        // ====================

        if (lastTelegramTime == 0 ||
            currentTime - lastTelegramTime >= TELEGRAM_COOLDOWN)
        {
            bool telegramSuccess =
                sendTelegramAlert(temperature, humidity);

            if (telegramSuccess)
            {
                lastTelegramTime = currentTime;
            }
        }


        // ====================
        // E-mail
        // ====================

        if (lastEmailTime == 0 ||
            currentTime - lastEmailTime >= EMAIL_COOLDOWN)
        {
            bool emailSuccess =
                sendEmailAlert(temperature, humidity);

            if (emailSuccess)
            {
                lastEmailTime = currentTime;
            }
        }
    }
}

bool isAlarmActive()
{
    return alarmActive;
}
