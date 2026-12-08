// Control del coche robot por USB (Web Serial) + Sensor Ultrasónico HC-SR04
// Compatible directamente con la web en modo "Serial HC-05 / HC-06" a 9600 baudios
// seleccionando el puerto USB del Arduino (ej. COM6).

// ═══════════════════════════════════════════════════════
//   PARÁMETROS CALIBRADOS
// ═══════════════════════════════════════════════════════

const int   VELOCIDAD_MAX       = 200;   // 0-255 (suave y controlable)
const int   VELOCIDAD_MINIMA    = 70;    // Evita tirones al arrancar
const float FACTOR_GIRO         = 0.6;   // Giro progresivo en diagonal
const float ZONA_MUERTA         = 0.1;   // Ignora pequeñas derivas del joystick

const unsigned long INTERVALO_TRIGGER = 100;  // Medición cada 100 ms (10 Hz)
const unsigned long INTERVALO_ENVIO   = 100;  // Envío de distancia a la web cada 100 ms
const long DISTANCIA_SIN_ECO          = 400;  // cm cuando no hay eco
const long TIMEOUT_ULTRASONIDO        = 20000; // ~340 cm máx

// ═══════════════════════════════════════════════════════
//   PINES
// ═══════════════════════════════════════════════════════

const int pinTrigger = 11;
const int pinEcho    = 12;
const int motorIzq1  = 5;
const int motorIzq2  = 6;
const int motorDer1  = 9;
const int motorDer2  = 10;

// ═══════════════════════════════════════════════════════
//   ESTADO INTERNO
// ═══════════════════════════════════════════════════════

float btX = 0.0;
float btY = 0.0;
unsigned long ultimoTrigger = 0;
unsigned long ultimoEnvio   = 0;
long distancia = DISTANCIA_SIN_ECO;

void setup() {
  Serial.begin(9600);
  Serial.setTimeout(5);

  pinMode(motorIzq1, OUTPUT);
  pinMode(motorIzq2, OUTPUT);
  pinMode(motorDer1, OUTPUT);
  pinMode(motorDer2, OUTPUT);
  pinMode(pinTrigger, OUTPUT);
  pinMode(pinEcho, INPUT);
  digitalWrite(pinTrigger, LOW);

  detenerMotores();
}

void loop() {
  unsigned long ahora = millis();

  // 1. DISPARAR SENSOR ULTRASÓNICO
  if (ahora - ultimoTrigger >= INTERVALO_TRIGGER) {
    ultimoTrigger = ahora;
    digitalWrite(pinTrigger, LOW);
    delayMicroseconds(2);
    digitalWrite(pinTrigger, HIGH);
    delayMicroseconds(10);
    digitalWrite(pinTrigger, LOW);

    long tiempo = pulseIn(pinEcho, HIGH, TIMEOUT_ULTRASONIDO);
    distancia = (tiempo == 0) ? DISTANCIA_SIN_ECO : tiempo / 59;
  }

  // 2. ENVIAR DISTANCIA A LA WEB POR USB
  if (ahora - ultimoEnvio >= INTERVALO_ENVIO) {
    ultimoEnvio = ahora;
    Serial.print("D:");
    Serial.println(distancia);
  }

  // 3. LEER JOYSTICK DESDE LA WEB POR USB
  if (Serial.available() > 0) {
    String cadena = Serial.readStringUntil('\n');
    int coma = cadena.indexOf(',');
    if (coma != -1) {
      btX = constrain(cadena.substring(0, coma).toFloat(), -1.0, 1.0);
      btY = constrain(cadena.substring(coma + 1).toFloat(), -1.0, 1.0);
    }
  }

  // 4. APLICAR ZONA MUERTA
  float ejeX = (abs(btX) < ZONA_MUERTA) ? 0.0 : btX;
  float ejeY = (abs(btY) < ZONA_MUERTA) ? 0.0 : btY;

  // 5. CALCULAR VELOCIDADES DIFERENCIALES
  int velocidadIzq = (ejeY + ejeX * FACTOR_GIRO) * VELOCIDAD_MAX;
  int velocidadDer = (ejeY - ejeX * FACTOR_GIRO) * VELOCIDAD_MAX;

  moverMotor(motorIzq1, motorIzq2, velocidadIzq);
  moverMotor(motorDer1, motorDer2, velocidadDer);
}

void moverMotor(int pin1, int pin2, int velocidad) {
  velocidad = constrain(velocidad, -VELOCIDAD_MAX, VELOCIDAD_MAX);

  if (abs(velocidad) < 10) {
    analogWrite(pin1, 0);
    analogWrite(pin2, 0);
    return;
  }

  int pwm = map(abs(velocidad), 10, VELOCIDAD_MAX, VELOCIDAD_MINIMA, VELOCIDAD_MAX);
  if (velocidad > 0) {
    analogWrite(pin1, pwm);
    analogWrite(pin2, 0);
  } else {
    analogWrite(pin1, 0);
    analogWrite(pin2, pwm);
  }
}

void detenerMotores() {
  analogWrite(motorIzq1, 0);
  analogWrite(motorIzq2, 0);
  analogWrite(motorDer1, 0);
  analogWrite(motorDer2, 0);
}
