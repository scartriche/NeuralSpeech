#define PinTimer 2
//#define RC ((SystemCoreClock / 1) / 32000) // La valeur de comparaison pour obtenir 32 kHz
#define RC 1313/2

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

void setup() {
  Serial.begin(460800); // Baud rate au maximum de l'Arduino Due
  pinMode(PinTimer, OUTPUT); // Pin pour analyser la fréquence du timer
  setupTimer(); // Configurer et lancer le timer
  setupADC(); // Configurer l'ADC
  setupDAC(); // Configurer le DAC
}

void loop() {
  if (ADC->ADC_ISR & ADC_ISR_EOC7) { // Vérifier si la conversion ADC est terminée pour le canal 7
    uint16_t adcValue = ADC->ADC_CDR[7]; // Lire la valeur ADC
    Serial.println(adcValue); // Afficher des valeurs de l'ADC sur le moniteur série
    DACC->DACC_CDR = DACC_CDR_DATA(adcValue); // Sortie sur le DAC des valeurs de l'ADC
    while (!(DACC->DACC_ISR & DACC_ISR_TXRDY)); // Attendre que le DAC soit prêt pour la prochaine donnée
  }
}