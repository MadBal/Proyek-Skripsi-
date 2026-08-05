#define FILTER_SAMPLES 17  // Jumlah sampel (ganjil lebih baik)

float phBuffer[FILTER_SAMPLES];
float tdsBuffer[FILTER_SAMPLES];
int phIndex = 0;
int tdsIndex = 0;

// Dipindah ke file-scope (bukan static lokal) supaya bisa direset dari luar
// saat relay baru saja pindah mode — mencegah sisa data transisi ikut terbawa.
float phFilteredVolt = -1;
float tdsFilteredVolt = -1;

void resetPHFilter() {
  phIndex = 0;
  phFilteredVolt = -1;  // getPH() akan re-inisialisasi dari sampel pertama yang baru
}

void resetTDSFilter() {
  tdsIndex = 0;
  tdsFilteredVolt = -1;
}

void initADC() {
  Wire.begin();
  // ------------ SETUP ADC ------------
  ads.setGain(GAIN_ONE);
  ads.setDataRate(RATE_ADS1115_128SPS);
  if (!ads.begin()) {
    Serial.println(F("Failed to initialize ADS."));
  }
  // ------------ SETUP ADC ------------
}

float getMedian(float *data, int n) {
  float temp[n];
  memcpy(temp, data, n * sizeof(float));

  // Bubble sort sederhana untuk mengurutkan data
  for (int i = 0; i < n - 1; i++) {
    for (int j = i + 1; j < n; j++) {
      if (temp[i] > temp[j]) {
        float swap = temp[i];
        temp[i] = temp[j];
        temp[j] = swap;
      }
    }
  }

  // Ambil nilai tengah
  return temp[n / 2];
}

// Membaca suhu larutan dari sensor DS18B20
float getTemp() {
  byte data[12];
  byte addr[8];

  if (!ds.search(addr)) {
    ds.reset_search();
    Serial.println(F("Addr is not found!"));
    return 0;
  }

  if (OneWire::crc8(addr, 7) != addr[7]) {
    Serial.println(F("CRC is not valid!"));
    return 0;
  }

  if (addr[0] != 0x10 && addr[0] != 0x28) {
    Serial.print(F("Device is not recognized"));
    return 0;
  }

  ds.reset();
  ds.select(addr);
  ds.write(0x44, 1);

  byte present = ds.reset();
  ds.select(addr);
  ds.write(0xBE);

  for (int i = 0; i < 9; i++) {
    data[i] = ds.read();
  }

  ds.reset_search();

  byte MSB = data[1];
  byte LSB = data[0];

  float tempRead = ((MSB << 8) | LSB);
  int TemperatureSum = tempRead / 16;

  // Serial.printf("Temp: %.2f\n", TemperatureSum);

  return TemperatureSum;
}

// Mengukur jarak sensor ke permukaan air (sensor ultrasonik HC-SR04)
void getDistance() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  long duration = pulseIn(ECHO, HIGH, 30000);
  if (duration == 0) {
    distance = distEmpty;
  } else {
    distance = (duration / 2.0) * 0.0343;
  }

  Serial.printf("Jarak : %i cm\n", distance);
  //  return distance;
}

// Mengonversi jarak (cm) menjadi persentase volume air di tandon
int persenAir(int distance) {
  int range = distEmpty - distFuel;
  int nilai = distEmpty - distance;
  int persen = (nilai * 100) / range;

  if (persen > 100) persen = 100;
  if (persen < 0) persen = 0;

  return persen;
}

// Membaca dan menghitung nilai pH dari tegangan sensor (hasil kalibrasi 3 titik)
float getPH() {
  adc0 = ads.readADC_SingleEnded(0);
  float rawVolt = ads.computeVolts(adc0);

  phBuffer[phIndex++] = rawVolt;
  if (phIndex >= FILTER_SAMPLES) phIndex = 0;

  float medianVolt = getMedian(phBuffer, FILTER_SAMPLES);

  if (phFilteredVolt == -1) phFilteredVolt = medianVolt;

  float alpha = 0.05;  // Nilai 0.01 - 0.1. Semakin kecil semakin halus.
  phFilteredVolt = (alpha * medianVolt) + (1.0 - alpha) * phFilteredVolt;

  volts0 = phFilteredVolt;

  float ph;
  if (phFilteredVolt >= ph7Voltage) {
    float slope = (7.0 - 4.0) / (ph7Voltage - ph4Voltage);
    ph = 7.0 + (phFilteredVolt - ph7Voltage) * slope;
  } else {
    float slope = (10.0 - 7.0) / (ph10Voltage - ph7Voltage);
    ph = 7.0 + (phFilteredVolt - ph7Voltage) * slope;
  }

  //  Serial.print("\t");
  //  Serial.println(ph, 2);
  return constrain(ph, 0.0, 14.0);
}

// Membaca dan menghitung nilai TDS (ppm) dari tegangan sensor, terkompensasi suhu
int getTDS(float temperature) {
  adc1 = ads.readADC_SingleEnded(2);
  float rawVolt = ads.computeVolts(adc1);

  tdsBuffer[tdsIndex++] = rawVolt;
  if (tdsIndex >= FILTER_SAMPLES) tdsIndex = 0;

  float medianVolt = getMedian(tdsBuffer, FILTER_SAMPLES);

  if (tdsFilteredVolt == -1) tdsFilteredVolt = medianVolt;

  float alpha = 0.1;  // Nilai 0.01 - 0.1. Semakin kecil semakin halus.
  tdsFilteredVolt = (alpha * medianVolt) + (1.0 - alpha) * tdsFilteredVolt;

  volts1 = tdsFilteredVolt;
  float voltage = volts1;

  float ecValue = (133.42 * voltage * voltage * voltage - 255.86 * voltage * voltage + 857.39 * voltage) * kValueTds;
  float ecValue25 = ecValue * (1.0 + 0.02 * (temperature - 25.0));
  int tds = ecValue25 * tdsFactor;

  return tds;
}

