const int PIN_BTN_START  = 2;   // לחצן START - INPUT_PULLUP
const int PIN_BTN_STOP   = 3;   // לחצן STOP  - INPUT_PULLUP
const int PIN_LIMIT_NC   = 6;   // מתג מכסה NC - INPUT_PULLUP (סגור=HIGH, פתוח=LOW)
const int PIN_DIR        = 5;   // כיוון מנוע לדרייבר
const int PIN_PWM        = 9;   // PWM למנוע 

const int PIN_LED_GREEN  = 7;   // RUNNING
const int PIN_LED_YELLOW = 8;   // STANDBY
const int PIN_LED_RED    = 12;  // FAULT

const int PIN_CURR_A0    = A0;  // חיישן זרם אנלוגי
const int PIN_EMERG_NC   = 4;

int motorPwmValue = 180;        // מהירות קבועה
int motorDirValue = HIGH;       // אם כיוון לא נכון - לשנות ל-LOW
int currentThresholdADC = 600;  // סף זרם (לכייל בשטח)

//  מצבים
const int STANDBY = 0;
const int RUNNING = 1;
const int FAULT   = 2;
int state = STANDBY;

void setup() {
  pinMode(PIN_BTN_START, INPUT_PULLUP);
  pinMode(PIN_BTN_STOP,  INPUT_PULLUP);
  pinMode(PIN_LIMIT_NC,  INPUT_PULLUP);
  pinMode(PIN_EMERG_NC,  INPUT_PULLUP);

  pinMode(PIN_DIR, OUTPUT);
  pinMode(PIN_PWM, OUTPUT);

  pinMode(PIN_LED_GREEN,  OUTPUT);
  pinMode(PIN_LED_YELLOW, OUTPUT);
  pinMode(PIN_LED_RED,    OUTPUT);

  // התחלה: מנוע כבוי, צהוב דולק
  analogWrite(PIN_PWM, 0);
  digitalWrite(PIN_LED_GREEN,  LOW);
  digitalWrite(PIN_LED_YELLOW, HIGH);
  digitalWrite(PIN_LED_RED,    LOW);
}

void loop() {
  // בדיקות בטיחות 
  bool lidOK   = (digitalRead(PIN_LIMIT_NC) == HIGH); // מכסה סגור?
  int  currAdc = analogRead(PIN_CURR_A0); 
  bool emergHit = (digitalRead(PIN_EMERG_NC) == LOW);   
  
  // זרם גבוה תמיד Fault
  if (currAdc > currentThresholdADC) state = FAULT;
  // חירום תמיד Fault
  if (emergHit) state = FAULT;
  // מכסה פתוח גורם Fault רק בזמן RUNNING (ב-STANDBY זה רק חיווי אדום בלחיצת Start)
  if (state == RUNNING && !lidOK) state = FAULT;         // זרם נוכחי

  // לוגיקה לפי מצב 
  if (state == STANDBY) {
    // LEDs + Motor
    digitalWrite(PIN_LED_GREEN,  LOW);
    digitalWrite(PIN_LED_YELLOW, HIGH);
    digitalWrite(PIN_LED_RED,    LOW);
    analogWrite(PIN_PWM, 0);

    // START (דיבאונס פשוט + המתנה לשחרור)
    if (digitalRead(PIN_BTN_START) == LOW) {
      delay(30);
      if (digitalRead(PIN_BTN_START) == LOW) {
        while (digitalRead(PIN_BTN_START) == LOW) { } // שחרור
        if (lidOK) {
          state = RUNNING;
        } else {
          // מקרה 1 לפי הדרישה: אדום נדלק, לא עוברים למצב אחר
          digitalWrite(PIN_LED_YELLOW, LOW);
          digitalWrite(PIN_LED_RED, HIGH);
          delay(500);
          digitalWrite(PIN_LED_RED, LOW);
          digitalWrite(PIN_LED_YELLOW, HIGH);
        }
      }
    }


  } else if (state == RUNNING) {
    // LEDs + Motor
    digitalWrite(PIN_LED_GREEN,  HIGH);
    digitalWrite(PIN_LED_YELLOW, LOW);
    digitalWrite(PIN_LED_RED,    LOW);
    digitalWrite(PIN_DIR, motorDirValue);
    analogWrite(PIN_PWM, motorPwmValue);

    // STOP
    if (digitalRead(PIN_BTN_STOP) == LOW) {
      delay(30);
      if (digitalRead(PIN_BTN_STOP) == LOW) {
        while (digitalRead(PIN_BTN_STOP) == LOW) { } // שחרור
        state = STANDBY;
      }
    }

  } else { // FAULT
    // LEDs + Motor off
    digitalWrite(PIN_LED_GREEN,  LOW);
    digitalWrite(PIN_LED_YELLOW, LOW);
    digitalWrite(PIN_LED_RED,    HIGH);
    analogWrite(PIN_PWM, 0);

    // יציאה מתקלה: הבעיה נפתרה + לחיצת STOP לאיפוס
    if (lidOK && (currAdc <= currentThresholdADC) && !emergHit) {
      if (digitalRead(PIN_BTN_STOP) == LOW) {
        delay(30);
        if (digitalRead(PIN_BTN_STOP) == LOW) {
          while (digitalRead(PIN_BTN_STOP) == LOW) { } // שחרור
          state = STANDBY;
        }
      }
    }
  }

  delay(5); // האטה ללולאה
}