# Smart Microalgae Bioreactor (ESP32 + Deep Learning)

Low-cost bioreactor prototype for microalgae that logs temperature, light and gas readings in real time with an ESP32, uploads them to Google Sheets over Wi-Fi, and uses the resulting dataset to train Deep Learning models.

Course project (Universidad Autónoma del Estado de México). Full report: [`docs/examen-parcial-2-bioreactor-inteligente-para-microalgas.pdf`](docs/examen-parcial-2-bioreactor-inteligente-para-microalgas.pdf) (in Spanish).

## How it works

```
 Sensors                 ESP32                   Cloud                  Analysis
┌──────────────┐     ┌──────────────┐     ┌──────────────────┐     ┌──────────────────┐
│ DS18B20 temp │──┐  │ Reads every  │     │ Google Apps      │     │ CSV export       │
│ LDR 5537     │──┼─▶│ ~9 s, sends  │────▶│ Script appends   │────▶│ Jupyter notebooks│
│ MQ-135 gas   │──┘  │ HTTP request │     │ rows to a Sheet  │     │ (TensorFlow)     │
└──────────────┘     └──────────────┘     └──────────────────┘     └──────────────────┘
```

**Hardware:** ESP32, DS18B20 waterproof temperature probe, LDR 5537 light sensor (voltage divider), MQ-135 air-quality sensor, 5 V air pumps for pneumatic agitation (air-lift style), plastic container.

## Repository structure

```
firmware/      ESP32 (Arduino) code
apps-script/   Google Apps Script that receives the readings and writes them to the Sheet
data/          Bioreactor_1.csv – data recorded by this prototype
notebooks/     Analysis notebooks (in Spanish)
docs/          Project report
```

## Data

`data/Bioreactor_1.csv` — about 23,000 readings taken every ~9 s from 10 to 13 December 2025 (~2.5 days, one culture).

| Column | Sensor | Notes |
|---|---|---|
| `Timestamp` | ESP32 / Sheets | Format `MM/DD/YYYY HH:MM:SS` |
| `Temperatura (°C)` | DS18B20 | Mostly between 18.6 and 19.6 °C |
| `Luminosidad (LDR)` | LDR 5537 | Raw 12-bit ADC value (0–4095) |
| `CO2 (ppm)` | MQ-135 | Estimated from the sensor's resistance ratio |
| `NH3 (ppm)` | MQ-135 | Same reading as CO2, different datasheet curve |

The file was exported from Excel: it is UTF-8 with BOM and ends with ~990 empty rows.

**Known logging bug.** The Apps Script used during the experiment writes `value || ""`, which turns a `0` into an empty cell. About 19 % of rows have empty CO2 and NH3: these are not missing data but the lowest gas readings, which were rounded to 0.0 by the firmware. The script is kept unchanged in `apps-script/` so the repository reflects how the data was produced; the fix is documented in the file.

## Notebooks

### 1. `Dataset_propio.ipynb` — classifier on the prototype's data

Pipeline: cleaning of MQ-135 spikes, exploratory analysis, a binary label and a dense neural network (Keras).

**How to read the result.** The label `actividad alta` is a rule defined on CO2 and NH3 (both between their 25th and 75th percentiles), and those same two variables are inputs to the model. The network therefore learns to reproduce the rule, so the ~100 % accuracy reflects that, not predictive power. Also, CO2 and NH3 come from the same MQ-135 reading (log correlation 0.998), so they are effectively one variable. This notebook demonstrates the data pipeline end to end; it does not predict algae growth.

### 2. `Dataset_Ruken_Missonnier.ipynb` — regression on a public dataset

Regression of algae population from light, nitrate, iron, phosphate, temperature, pH and CO2, using the [Algae Growth in the Laboratory](https://www.kaggle.com/datasets/rukenmissonnier/research-on-algae-growth-in-the-laboratory) dataset by Ruken Missonnier (Kaggle). The dataset is downloaded with `kagglehub` and is not included in this repository.

- Test R² ≈ 0.96.
- Permutation importance: light dominates by orders of magnitude. The differences among pH, nitrate and iron are within their error bars, so their ranking is not conclusive.
- The pH and CO2 columns look uniformly distributed, which suggests the dataset may be synthetic.

## Flashing the firmware

1. Install the ESP32 board package and the `OneWire` and `DallasTemperature` libraries in the Arduino IDE.
2. In `firmware/bioreactor_IoT/`, copy `config.example.h` to `config.h` and fill in your Wi-Fi credentials and the Apps Script URL. `config.h` is ignored by git.
3. Deploy `apps-script/apps_script.gs` as a web app from a Google Sheet (Extensions → Apps Script → Deploy → Web app) and use its `/exec` URL as `SCRIPT_URL`.
4. Open `bioreactor_IoT.ino` and upload it to the ESP32.

## Running the notebooks

```bash
pip install -r requirements.txt
cd notebooks
jupyter notebook
```

Run from `notebooks/` so the relative path `../data/` resolves. The Kaggle notebook needs internet access.

## Limitations

- **No biomass measurement.** None of the recorded variables directly measures algae growth. A real growth label would need optical density (e.g. 680/750 nm), cell counts or dry weight.
- **Light sensor saturated.** About 97 % of LDR readings are at 4095, the ADC maximum. The light was kept on throughout the experiment, and the voltage divider needs a different resistor for this light level.
- **MQ-135.** Not calibrated (generic R0). It is not CO2-specific, and its two "gases" are one measurement. An NDIR sensor (e.g. SCD30/SCD41) would give real CO2.
- **Short experiment.** One culture, ~2.5 days, very little temperature variation.

## Credits

- **Carlos E. Franco A.** and **Heidy C. Estrada G.** — design, build, data collection and report.
- Course supervised by Dr. Jaime García, Universidad Autónoma del Estado de México.
- Public dataset: Ruken Missonnier, *Algae Growth in the Laboratory*, Kaggle.
- The ESP32 firmware was written with the help of the Qwen AI assistant.

## License

Code is released under the [MIT License](LICENSE). The Kaggle dataset keeps its own license and is not redistributed here.
