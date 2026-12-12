#ifndef ALARM_H
#define ALARM_H

void alarmInit();
//alarm sistemini başlat
void checkAlarm(float temperature, float humidity);
//sıcaklık ve nem eşikleri aşılırsa alarmı tetikler
bool isAlarmActive();
//alarmın o an aktif olup olmadığı

#endif