#define F_CPU 16000000UL
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <LiquidCrystal.h>
#include <Arduino.h>
#include <string.h>
#include "BIT_MATH.h"

// =========================================================
// خريطة التوصيل الفعلية:
//   LCD    -> PORTA (RS=PA1, EN=PA2, D4=PA3, D5=PA4, D6=PA5, D7=PA6)
//   Keypad Rows -> PORTB (PB4-PB7)
//   Keypad Cols -> PORTD (PD2-PD5)
// =========================================================

LiquidCrystal lcd(PIN_A1, PIN_A2, PIN_A3, PIN_A4, PIN_A5, PIN_A6);

// Buzzer على PC5 - محتاجين نعطّل JTAG عشان PC5 من بنات الـ JTAG (TDI)
#define BUZZER_PIN PC5

// LED أحمر على PC0 - يضيء في كل حالات الخطأ
#define LED_PIN PC0
void disableJTAG()
{
  MCUCR |= (1 << JTD);
  MCUCR |= (1 << JTD); // لازم يتكتب مرتين على التوالي بحسب الداتاشيت
}

void buzzerInit()
{
  DDRC |= (1 << BUZZER_PIN);
  PORTC &= ~(1 << BUZZER_PIN); // مطفي في البداية
}

void ledInit()
{
  DDRC |= (1 << LED_PIN);
  PORTC &= ~(1 << LED_PIN); // مطفي في البداية
}

void ledOn()
{
  PORTC |= (1 << LED_PIN);
}

void ledOff()
{
  PORTC &= ~(1 << LED_PIN);
}

void buzzOn()
{
  PORTC |= (1 << BUZZER_PIN);
}

void buzzOff()
{
  PORTC &= ~(1 << BUZZER_PIN);
}

// بيب واحد قصير - يستخدم عند الدخول الصح
void buzzSuccess()
{
  buzzOn();
  delay(150);
  buzzOff();
}

// 3 بيبات قصيرة - يستخدم عند الدخول الغلط
void buzzFail()
{
  for (int i = 0; i < 3; i++)
  {
    buzzOn();
    delay(100);
    buzzOff();
    delay(100);
  }
}

// تنبيه موحّد لكل حالات الخطأ: LED أحمر + بيب، يستخدم في
// Wrong Login, Wrong ID, Same User, No Balance, Wrong Choice...إلخ
void errorAlert()
{
  ledOn();
  buzzFail();
  ledOff();
}

char keys[4][4] = {
  {'7','8','9','A'},
  {'4','5','6','B'},
  {'1','2','3','C'},
  {'*','0','#','D'}
};

void io_init()
{
  // الصفوف: PB4-PB7 output, نبدأ بيهم HIGH (غير مفعّلين)
  DDRB |= 0xF0;
  PORTB |= 0xF0;

  // الأعمدة: PD2-PD5 input with pull-up
  DDRD &= ~0x3C;
  PORTD |= 0x3C;
}

// =========================================================
// بنى البيانات: char arrays ثابتة بدل String
// عشان نتجنب مشاكل الـ heap fragmentation على الـ 2KB SRAM
// =========================================================
struct User
{
  char id[5];    // 4 أرقام + '\0'
  char pass[5];  // 4 أرقام + '\0'
  long balance;
};

User user1 = {"1111", "1234", 5000};
User user2 = {"2222", "5678", 3000};


User *currentUser = NULL;

char getKey()
{
  for (int r = 0; r < 4; r++)
  {
    // كل الصفوف HIGH (غير مفعّلة)
    PORTB |= 0xF0;

    // نفعّل صف واحد بس (نخليه LOW) - الصفوف بتبدأ من bit 4
    PORTB &= ~(1 << (4 + r));

    for (int c = 0; c < 4; c++)
    {
      // العمود بيبقى LOW لما الزرار يتضغط - الأعمدة بتبدأ من bit 2
      if (!(PIND & (1 << (2 + c))))
      {
        delay(20); // debounce
        while (!(PIND & (1 << (2 + c)))); // انتظار رفع الضغط
        return keys[r][c];
      }
    }
  }
  return '\0';
}

// بيملأ buf برقم عدد أرقامه "digits" بالظبط (زي إدخال الـ ID/Password)
// buf لازم يكون حجمه >= digits+1
void readFixedNumber(char *buf, int digits)
{
  int idx = 0;
  while (idx < digits)
  {
    char key = getKey();
    if (key >= '0' && key <= '9')
    {
      buf[idx] = key;
      idx++;
      lcd.print('*');
    }
  }
  buf[idx] = '\0';
}

// بيملأ buf لحد ما المستخدم يدوس '#' أو يوصل maxLen
// '*' بتمسح كل اللي اتكتب
void readValue(char *buf, int maxLen)
{
  int idx = 0;
  buf[0] = '\0';

  while (1)
  {
    char key = getKey();

    if (key >= '0' && key <= '9')
    {
      if (idx < maxLen - 1)
      {
        buf[idx] = key;
        idx++;
        buf[idx] = '\0';
        lcd.print(key);
      }
    }
    else if (key == '*')
    {
      idx = 0;
      buf[0] = '\0';
      lcd.clear();
      lcd.setCursor(0, 1);
    }
    else if (key == '#')
    {
      return;
    }
  }
}

bool login()
{
  char id[5];
  char pass[5];

  lcd.clear();
  lcd.print("Enter ID");
  lcd.setCursor(0, 1);
  readFixedNumber(id, 4);

  delay(300);

  lcd.clear();
  lcd.print("Password");
  lcd.setCursor(0, 1);
  readFixedNumber(pass, 4);

  if (strcmp(id, user1.id) == 0 && strcmp(pass, user1.pass) == 0)
  {
    currentUser = &user1;
    return true;
  }
  if (strcmp(id, user2.id) == 0 && strcmp(pass, user2.pass) == 0)
  {
    currentUser = &user2;
    return true;
  }
  return false;
}

// بتكرر محاولة الـ login لحد ما تنجح، مع رسائل الخطأ والـ buzzer/LED
// تُستخدم في setup() الأول، وكمان في زرار الرجوع للـ login (A)
void doLogin()
{
  while (!login())
  {
    errorAlert();
    lcd.clear();
    lcd.print("Wrong Login");
    delay(1500);
  }

  buzzSuccess();
  lcd.clear();
  lcd.print("Welcome");
  delay(1500);
}

// يرجع الجهاز لشاشة الـ login تاني (زرار A)
void logout()
{
  currentUser = NULL;
  lcd.clear();
  lcd.print("Logging out");
  delay(1000);

  doLogin();
}

void showBalance()
{
  char buf[12]; // كفاية لأي long + علامة سالب + null terminator

  lcd.clear();
  lcd.print("Balance:");
  lcd.setCursor(0, 1);

  ltoa(currentUser->balance, buf, 10); // تحويل الرقم لنص يدويًا (مافيش heap allocation)
  lcd.print(buf);

  delay(3000);
}

void deposit()
{
  char buf[12];

  lcd.clear();
  lcd.print("Amount:");
  lcd.setCursor(0, 1);

  readValue(buf, sizeof(buf));
  long amount = atol(buf);

  currentUser->balance += amount;

  lcd.clear();
  lcd.print("Done");
  delay(1500);
}

void withdraw()
{
  char buf[12];

  lcd.clear();
  lcd.print("Amount:");
  lcd.setCursor(0, 1);

  readValue(buf, sizeof(buf));
  long amount = atol(buf);

  if (amount <= currentUser->balance)
  {
    currentUser->balance -= amount;
    lcd.clear();
    lcd.print("Success");
  }
  else
  {
    errorAlert();
    lcd.clear();
    lcd.print("INSUFFICIENT");
    lcd.setCursor(0, 1);
    lcd.print("Balance");
  }
  delay(2000);
}

void transfer()
{
  char idBuf[12];
  char amountBuf[12];

  lcd.clear();
  lcd.print("Receiver ID");
  lcd.setCursor(0, 1);

  readValue(idBuf, sizeof(idBuf));

  User *receiver = NULL;

  if (strcmp(idBuf, user1.id) == 0) receiver = &user1;
  if (strcmp(idBuf, user2.id) == 0) receiver = &user2;

  if (receiver == NULL)
  {
    errorAlert();
    lcd.clear();
    lcd.print("Wrong ID");
    delay(2000);
    return;
  }

  if (receiver == currentUser)
  {
    errorAlert();
    lcd.clear();
    lcd.print("Same User");
    delay(2000);
    return;
  }

  lcd.clear();
  lcd.print("Amount");
  lcd.setCursor(0, 1);

  readValue(amountBuf, sizeof(amountBuf));
  long amount = atol(amountBuf);

  if (amount > currentUser->balance)
  {
    errorAlert();
    lcd.clear();
    lcd.print("INSUFFICIENT");
    lcd.setCursor(0, 1);
    lcd.print("Balance");
    delay(2000);
    return;
  }

  currentUser->balance -= amount;
  receiver->balance += amount;

  lcd.clear();
  lcd.print("Transferred");
  delay(2000);
}

void menu()
{
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("1T 2W 3D 4B");
  lcd.setCursor(0, 1);
  lcd.print("Choose:");
}

void loop()
{
  menu();

  char key = '\0';
  while (key == '\0')
  {
    key = getKey();
  }

  switch (key)
  {
    case '1': transfer();     break;
    case '2': withdraw();     break;
    case '3': deposit();      break;
    case '4': showBalance();  break;
    case 'A': logout();       break;
    default:
      errorAlert();
      lcd.clear();
      lcd.print("Wrong Choice");
      delay(1000);
      break;
  }
}

void setup()
{
  disableJTAG();  // لازم قبل ما نلمس PC5
  buzzerInit();
  ledInit();
  io_init(); // تهيئة الصفوف/الأعمدة بالـ registers المباشرة

  lcd.begin(16, 2);

  lcd.clear();
  lcd.print("Hi Client");
  delay(2000);

  doLogin();
}

int main()
{
  init();
  setup();

  while (1)
  {
    loop();
  }

  return 0;
}