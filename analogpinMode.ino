int pin=A0;
void setup() {
  pinMode(pin,INPUT);
  Serial.begin(9600);
}

void loop() {
  int value = analogRead(pin);
  float voltage=value*5.0/1023.0;
  Serial.println(voltage);
  delay(500);
}
