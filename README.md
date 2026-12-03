# ASM503 – Fingerprint Biometric System

## 1. Project Overview

This project was developed as part of the ASM503 – Intelligent Systems Engineering course.

The main objective is to implement fingerprint image processing operations and explore different techniques used in biometric systems.

The project includes image format conversion, fingerprint segmentation, orientation estimation, frequency estimation, and image comparison tools.

## 2. Technologies and Tools

- C
- C++
- Python
- OpenCV
- NBIS (NIST Biometric Image Software)
- libtiff
- pyfing
- GCC / G++

## 3. Project Structure

```text
ASM503-Fingerprint-Biometric-System/
│
├── src/
│   ├── tiff2raw/
│   ├── raw2bmp/
│   ├── raw2an2k/
│   ├── comp_img/
│   ├── gmfs/
│   ├── gbfoe/
│   └── xsffe/
│
├── screenshots/
│   ├── 101_1.bmp
│   ├── 101_1_gmfs.png
│   ├── 101_1_strength.png
│   ├── frequency.png
│   └── orientation.png
│
└── README.md
```

## 4. Implemented Components

| Component | Description |
|---|---|
| TIFF2RAW | Converts TIFF fingerprint images into RAW format. |
| RAW2BMP | Converts RAW images into BMP format. |
| RAW2AN2K | Generates ANSI/NIST Type-14 fingerprint records. |
| COMP_IMG | Compares fingerprint images. |
| GMFS | Performs fingerprint image segmentation. |
| GBFOE | Estimates fingerprint ridge orientation. |
| XSFFE | Estimates fingerprint ridge frequency. |

## 5. Results

### 5.1 Original Fingerprint Image

![Original Fingerprint](screenshots/101_1.bmp)

### 5.2 Fingerprint Segmentation – GMFS

![GMFS Result](screenshots/101_1_gmfs.png)

### 5.3 Orientation Estimation – GBFOE

![Orientation Result](screenshots/orientation.png)

### 5.4 Orientation Strength

![Orientation Strength](screenshots/101_1_strength.png)

### 5.5 Frequency Estimation – XSFFE

![Frequency Result](screenshots/frequency.png)

## 6. Compilation

Each component has its own Makefile.

Example:

```bash
cd src/tiff2raw
make
```

The same compilation procedure can be followed for the other components.

## 7. Project Status

The following components have been implemented:

- TIFF to RAW image conversion
- RAW to BMP image conversion
- ANSI/NIST Type-14 record generation
- Fingerprint image comparison
- Fingerprint segmentation
- Fingerprint orientation estimation
- Fingerprint frequency estimation

The following assignment components remain incomplete:

- Gabor-based fingerprint enhancement (GBFEN)
- Minutiae extraction and fingerprint matching
- Genuine and impostor score generation
- DET curve generation and EER calculation

## 8. Notes

The original fingerprint database and generated intermediate files are not included in this repository.

This repository contains the source code and selected sample processing results developed for the ASM503 academic project.
