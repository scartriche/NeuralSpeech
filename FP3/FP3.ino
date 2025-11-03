#define PinTimer 2
//#define RC ((SystemCoreClock / 1) / 32000) // La valeur de comparaison pour obtenir 32 kHz
#define PinButton 3 // Ajouter une nouvelle constante pour le pin du bouton
#define RC 1313/2
#define BUFFER_SIZE 29
#define OUTPUT_SIZE 100


static int filter_taps[BUFFER_SIZE] = {
  -716,
  -483,
  -107,
  631,
  1396,
  1698,
  1199,
  5,
  -1261,
  -1709,
  -660,
  1908,
  5217,
  7995,
  9077,
  7995,
  5217,
  1908,
  -660,
  -1709,
  -1261,
  5,
  1199,
  1698,
  1396,
  631,
  -107,
  -483,
  -716
};

/*
static double filter_taps[BUFFER_SIZE] = {
  -0.021843948667450607,
  -0.01474132004862091,
  -0.0032713680728900605,
  0.019266132532763252,
  0.042595391106273486,
  0.05180600442027014,
  0.03658519789723003,
  0.00016424712658239836,
  -0.038475348594280305,
  -0.05216116841541268,
  -0.020131963649264433,
  0.05821978584917532,
  0.15920291211016632,
  0.24398642457579028,
  0.27702113464969536,
  0.24398642457579028,
  0.15920291211016632,
  0.05821978584917532,
  -0.020131963649264433,
  -0.05216116841541268,
  -0.038475348594280305,
  0.00016424712658239836,
  0.03658519789723003,
  0.05180600442027014,
  0.042595391106273486,
  0.019266132532763252,
  -0.0032713680728900605,
  -0.01474132004862091,
  -0.021843948667450607
};
*/

uint16_t fifoBuffer[BUFFER_SIZE] = {0};
uint8_t bufferIndex = 0;
volatile bool sendData = false;
unsigned long stopTime = 0;
uint8_t downsampleCounter = 0;

void setupTimer() {
  pmc_set_writeprotect(false);
  pmc_enable_periph_clk(ID_TC0); // Activer le périphérique Timer

  Tc *tc = TC0;
  tc->TC_CHANNEL[0].TC_CCR = TC_CCR_CLKDIS; // Désactiver le compteur
  tc->TC_CHANNEL[0].TC_IDR = ~0U; // Désactiver toutes les interruptions
  tc->TC_CHANNEL[0].TC_SR; // Effacer le registre de statut
  tc->TC_CHANNEL[0].TC_CMR = TC_CMR_TCCLKS_TIMER_CLOCK1 | TC_CMR_CPCTRG; // Configurer le registre TC_CMR
  tc->TC_CHANNEL[0].TC_RC = RC; // Valeur du registre de comparaison
  tc->TC_CHANNEL[0].TC_IER = TC_IER_CPCS; // Activer l'interruption par RC Compare
  tc->TC_CHANNEL[0].TC_CCR = TC_CCR_CLKEN | TC_CCR_SWTRG; // Activer le compteur

  NVIC_EnableIRQ(TC0_IRQn); // Activer l'interruption dans le NVIC de la Due
}

void TC0_Handler() {
  Tc *tc = TC0;
  if ((tc->TC_CHANNEL[0].TC_SR & TC_SR_CPCS) != 0) { // Lire et effacer le drapeau d'interruption
    digitalWrite(PinTimer, !digitalRead(PinTimer)); // Changer l'état du pin timer pour analyser la fréquence du timer sur oscilloscope
    ADC->ADC_CR = ADC_CR_START; // Lancer manuellement la conversion de l'ADC
  }
}

void setupADC() {
  pmc_enable_periph_clk(ID_ADC); // Activer le périphérique ADC
  ADC->ADC_MR = ADC_MR_TRGEN_DIS // Désactiver le déclencheur externe
              | ADC_MR_PRESCAL(1) // Configurer le prescaler
              | ADC_MR_STARTUP_SUT64 // Temps de démarrage
              | ADC_MR_TRACKTIM(2) // Temps de suivi
              | ADC_MR_TRANSFER(2); // Temps de transfert
  ADC->ADC_CHER = ADC_CHER_CH7; // Sélectionner le canal 7 (A0)
}

void setupDAC() {
  PMC->PMC_PCER1 |= PMC_PCER1_PID38; // Activer le périphérique DAC
  DACC->DACC_MR = DACC_MR_TRGEN_DIS // Désactiver le déclencheur externe
                | DACC_MR_USER_SEL_CHANNEL1 // Sélectionner le canal 1
                | DACC_MR_WORD_HALF // Largeur de mot de 16 bits (0 - 4095)
                | DACC_MR_REFRESH(1) // Temps de rafraîchissement
                | DACC_MR_STARTUP_8 // Temps de démarrage
                | DACC_MR_MAXS; // Utiliser le contrôleur DMA pour les transferts DAC
  DACC->DACC_CHER = DACC_CHER_CH1; // Activer le canal 1 du DAC
  DACC->DACC_IER |= DACC_IER_EOC; // Activer l'interruption
  NVIC_EnableIRQ(DACC_IRQn); // Activer l'interruption DACC_IRQn dans le NVIC
}

void DACC_Handler() {
  DACC->DACC_ISR;  // Effacer le registre d'état "status register"
}

uint16_t applyFIRFilter() {
  int32_t acc = 0;
  //double acc = 0.0;

  for (int i = 0; i < BUFFER_SIZE; i++) {
    uint16_t index = (bufferIndex + BUFFER_SIZE - i) % BUFFER_SIZE;
    acc += (int32_t)filter_taps[i] * (int32_t)fifoBuffer[index];
    //acc += filter_taps[i] * fifoBuffer[index];
  }

  return (uint16_t)(acc >> 15); // Shift de 15 bits pour repasser sur 16 bits
  //return (uint16_t)acc;
}

void setup() {
  Serial.begin(460800); // Baud rate au maximum de l'Arduino Due
  pinMode(PinTimer, OUTPUT); // Pin pour analyser la fréquence du timer
  pinMode(PinButton, INPUT_PULLUP); // Configurer le bouton avec une résistance de pull-up interne
  setupTimer(); // Configurer et lancer le timer
  setupADC(); // Configurer l'ADC
  setupDAC(); // Configurer le DAC
}

void loop() {
  if (digitalRead(PinButton) == HIGH && !sendData) { // Vérifie si le bouton est appuyé
    sendData = true; // Commencer à envoyer les données
    stopTime = millis() + 1000; // Définir le temps d'arrêt à une seconde plus tard
  }

  if (sendData && millis() < stopTime) {
    if (ADC->ADC_ISR & ADC_ISR_EOC7) { // Vérifier si la conversion ADC est terminée pour le canal 7
      uint16_t adcValue = ADC->ADC_CDR[7]; // Lire la valeur ADC

      // Ajouter la nouvelle valeur dans le buffer FIFO
      fifoBuffer[bufferIndex] = adcValue;
      bufferIndex = (bufferIndex + 1) % BUFFER_SIZE; // Mettre à jour l'index circulaire

      // Appliquer le filtre FIR
      uint16_t filteredValue = applyFIRFilter();

      // Down-sampling: ne traiter qu'un échantillon sur 4
      if (downsampleCounter == 0) {
        // Envoyer la valeur filtrée au DAC
        DACC->DACC_CDR = DACC_CDR_DATA(filteredValue);

        // Récupérer les 8 bits inférieurs
        uint8_t lowByte = filteredValue & 0xFF;
        // Récupérer les 8 bits supérieurs
        uint8_t highByte = (filteredValue >> 8) & 0xFF;
        // Envoyer les deux octets via le port série
        Serial.write(lowByte);
        Serial.write(highByte);
      }

      // Mettre à jour le compteur de down-sampling
      downsampleCounter = (downsampleCounter + 1) % 4;
    }
  } else if (millis() >= stopTime) {
    sendData = false; // Arrêter l'envoi des données après une seconde
  }
  /*} else {
    // Si le bouton n'est pas appuyé, envoyer des valeurs nulles
    DACC->DACC_CDR = DACC_CDR_DATA(0);
    //Serial.println("0 0");
  }*/
}
