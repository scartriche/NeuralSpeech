# 🎙️ NeuralSpeech Project: "Red/Blue" Embedded Voice Recognition (Keyword Spotting)

## 🌟 Project Overview

This project was developed as a joint effort for two courses (**Signal Processing** and **Embedded Computing/AI**) during my **first year of Engineering School (equivalent to undergraduate year 3 - Bac+3)**. It implements a complete **Keyword Spotting** system, demonstrating the integration of low-level signal processing with a deep learning model on a microcontroller.

**Objective:** To deploy an **Edge AI** system on an **Arduino Due** micro-controller capable of recognizing two specific French keywords: "**ROUGE**" (Red) and "**BLEU**" (Blue). The recognized word triggers the activation of the corresponding colored LED.

### Core Technical Aspects

| Domain | Technical Element | Detail |
| :--- | :--- | :--- |
| **Use Case** | **Keyword Spotting (KWS)** | Classification of short, discrete audio commands ("Rouge", "Bleu"). |
| **Microcontroller** | **Arduino Due** (SAM3X8E) | Utilizes low-level register control for ADC, DAC, and Timer configuration to optimize speed. |
| **Signal Processing** | **FIR Filter** (29 Taps) | Digital Signal Processing (DSP) for noise reduction. |
| **Feature Extraction** | **MFCC** (13 Coefficients) | **Mel-Frequency Cepstral Coefficients** extracted in real-time at $\approx \mathbf{8 \, \text{kHz}}$. |
| **Artificial Intelligence** | **CNN/MLP** (TensorFlow/Keras) | A deep learning model optimized for the **2-class** (Rouge/Bleu) audio classification task. |
| **Deployment** | **Embedded Inference** | The trained model's weights (`weights_arduino.h`) are implemented in C/C++ for on-device prediction. |

---

## 🏗️ Architecture and Workflow

The project is divided into two phases: PC-based training and real-time embedded inference.

### Phase 1: Training and Weight Generation (PC - Python)

1.  **Data Preparation:** Audio recordings of "rouge" and "bleu" are converted into sequential **MFCC feature matrices** (47 Frames x 13 Coefficients).
2.  **Model Training:** The **`main.py`** script uses **TensorFlow/Keras** to train a CNN architecture (Conv2D, BatchNormalization, Dense layers) for pattern recognition.
3.  **Export:** The optimized weights and biases are extracted and converted into the **`weights_arduino.h`** C/C++ header file, ready for the embedded environment.

### Phase 2: Embedded Inference (Arduino Due)

1.  **Acquisition & DSP:** The **`FP4.ino`** code performs low-level ADC reading, FIR filtering, and real-time **MFCC extraction** from the audio captured by the MAX9814 microphone.
2.  **Classification:** The MFCC features are processed by the CNN/MLP model structure, which is compiled using the provided **`weights_arduino.h`** file.
3.  **Action:** The resulting prediction (Class 0: ROUGE, Class 1: BLEU) activates the corresponding LED output pin.

---

## 🔌 Hardware and Connections

The hardware setup is based on the provided electronic design files created with **KiCad**.

* **Microcontroller:** Arduino Due.
* **Audio Input:** MAX9814 Microphone Amplifier module (Connected to **Analog Pin A7**).
* **Output:** Red LED and Blue LED (connected to digital pins).

*Refer to the `hardware/` folder for the full KiCad schematic (`Archi-Matérielle.kicad_sch`) and the Fritzing wiring diagram (`Archi-Matérielle_bb.jpg`).*

---

## 🚀 Getting Started

### 1. Python Environment

Install the necessary dependencies for the training script:

```bash
pip install tensorflow numpy
```

To run the training script:

```bash
python python_ia/main.py
```

### 2\. Arduino Deployment

1.  **Dependencies:** You must install the **`arduinoMFCC.h`** library in your Arduino IDE libraries folder.
2.  **Code Setup:** Place **`FP4.ino`** and **`weights_arduino.h`** within the project folder.
3.  **Upload:** Select **Arduino Due (Programming Port)** as the target board and upload the **`FP4.ino`** sketch.
4.  **Test:** Pronounce "ROUGE" or "BLEU" clearly. The system should light up the predicted LED.

-----

## 📂 Repository Structure

The project code is organized into folders corresponding to the development steps and module type.

```
.
├── FP1/                             # Initial step: Timer, ADC, DAC setup (low-level acquisition)
├── FP2/                             # Step 2: Integration of the FIR Filter (DSP)
├── FP3/                             # Step 3: Implementation of down-sampling and timed capture (1 second)
├── FP4/                             # Final embedded code: MFCC extraction + weights_arduino.h (Inference)
│   └── FP4.ino
├── FP5/                             # Python Code for Training
│   ├── main.py                      # TensorFlow/Keras Training Script
│   └── weights_arduino.h
├── README.md
├── ING3_TD7_ALKIZIM_LE_MORICE_ROUSSEL_VACHEZ.pdf                   # Final Report
└── ING3-TD7_VACHEZ_LE_MORICE_ROUSSEL_ALKIZIM_NeuralSpeech.pdf      # Slides for presentation
```

-----

## 🎓 Skills Demonstrated

This project showcases competence in the following areas, achieved in spring 2024:

  * **Embedded Computing:** Low-level programming, real-time control, and performance optimization on microcontrollers.
  * **Digital Signal Processing (DSP):** Implementation of digital filters (FIR) and feature extraction techniques (MFCC).
  * **Artificial Intelligence:** CNN model design, training, and deployment for **Keyword Spotting**.
  * **TinyML / Edge AI:** Successfully deploying a deep learning model onto a resource-constrained device.

<!-- end list -->

```