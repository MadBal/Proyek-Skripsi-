void initLCD() {
  // ------------ SETUP LCD ------------
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcdPrintCenter(0, "MELON HYDROPONIC");
  // ------------ SETUP LCD ------------
}

void lcdPrintCenter(int row, String text) {
  int len = text.length();
  int startPos = (20 - len) / 2;

  lcd.setCursor(startPos, row);
  lcd.print(text);
}

void lcdClear(int row) {
  lcd.setCursor(0, row);
  lcd.print("                    ");
}

// Menampilkan data sensor & status valve terkini pada layar LCD
void updateLCD() {
  bool valveNutrisiAktif = digitalRead(VALVE_NUT_A) == HIGH;
  bool valveAirAktif = digitalRead(VALVE_WATER) == HIGH;

  lcd.setCursor(0, 1);
  lcd.print("Tmp ");
  lcd.print(valTemp, 1);
  lcd.write(223);
  lcd.print("C");
  lcd.setCursor(18, 1);
  lcd.print("  ");
  lcd.setCursor(12, 1);
  lcd.print("Vol ");
  lcd.print(volWater);
  lcd.print("%");

  lcd.setCursor(8, 2);
  lcd.print(" ");
  lcd.setCursor(0, 2);
  lcd.print("pH  ");
  lcd.print(valPH, 2);
  lcd.setCursor(12, 2);
  lcd.print("Ntr ");
  lcd.print(valveNutrisiAktif ? "ON " : "OFF");

  lcd.setCursor(8, 3);
  lcd.print("   ");
  lcd.setCursor(0, 3);
  lcd.print("TDS ");
  lcd.print(valTDS);
  lcd.print("ppm");
  lcd.setCursor(12, 3);
  lcd.print("Wtr ");
  lcd.print(valveAirAktif ? "ON " : "OFF");
}
