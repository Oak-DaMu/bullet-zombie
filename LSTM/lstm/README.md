# Bulletzombie LSTM “幽灵宝宝”硬件外设数据采集时序模型训练架构层
- LSTM 时序模型训练架构层
```
cargo run

cd db/
python t_data.py # 传感器模拟数据采集

open InfluxDB.csv
```
- Log
```
# log
>>> [Da Mu] Say: Successfully created CUDA device 0 <<<
>>> [Da Mu] Say: csv data len: 80, 80 <<<
>>> [Da Mu] Say: normalized: 80 <<<
>>> [Da Mu] Say: class: 80 <<<
>>> [Da Mu] Say: Z-score Fingerprint mean: [112265.0, 584.35504] <<<
>>> [Da Mu] Say: Z-score Fingerprint SD: [35665.918, 193.69463] <<<
>>> [Da Mu] Say: csv data len: 20, 20 <<<
>>> [Da Mu] Say: normalized: 20 <<<
>>> [Da Mu] Say: class: 20 <<<
>>> [Da Mu] Say: Z-score Fingerprint mean: [130605.0, 592.11] <<<
>>> [Da Mu] Say: Z-score Fingerprint SD: [33909.227, 231.11043] <<<
[Da Mu] Say: x_tra data: Tensor[dims 10, 5, 2; f32, cuda:0]
[Da Mu] Say: y_tra data: Tensor[dims 10; f32, cuda:0]
[Da Mu] Say: x_eval data: Tensor[dims 10, 5, 2; f32, cuda:0]
[Da Mu] Say: y_eval data: Tensor[dims 10; f32, cuda:0]
>>> [Da Mu] Say: Step 10: Train Loss: 0.681651, Eval Loss: 0.626023 <<<
>>> [Da Mu] Say: Step 20: Train Loss: 0.656615, Eval Loss: 0.628898 <<<
>>> [Da Mu] Say: Step 30: Train Loss: 0.631887, Eval Loss: 0.632276 <<<
>>> [Da Mu] Say: Step 40: Train Loss: 0.606912, Eval Loss: 0.636036 <<<
>>> [Da Mu] Say: Step 50: Train Loss: 0.581299, Eval Loss: 0.639865 <<<
>>> [Da Mu] Say: Step 60: Train Loss: 0.554757, Eval Loss: 0.643363 <<<
>>> [Da Mu] Say: Step 70: Train Loss: 0.526986, Eval Loss: 0.646490 <<<
>>> [Da Mu] Say: Step 80: Train Loss: 0.497706, Eval Loss: 0.649843 <<<
>>> [Da Mu] Say: Step 90: Train Loss: 0.466725, Eval Loss: 0.654472 <<<
>>> [Da Mu] Say: Step 100: Train Loss: 0.433996, Eval Loss: 0.661507 <<<
```
![Bulletzombie_loss_curves](./Bulletzombie_loss_curves.png)
- 层架构

![PCB](./lstm.png)
- Files
```
📦 LSTM
├── 📂 db
│   ├── 📄 config
│   ├── 📄 README.md
│   └──📄 t_data.py
├── 📂 src
│   ├── 📄 csv.rs
│   ├── 📄 dataset.rs
│   ├── 📄 lib.rs
│   ├── 📄 main.rs
│   ├── 📄 normalization.rs
│   └── 📄 plotters.rs
├── 📂 target
├── 📄 .gitignore
├── 📄 Bulletzombie_eval_model.safetensors
├── 📄 Bulletzombie_loss_curves.png
├── 📄 Cargo.lock
├── 📄 Cargo.toml
├── 📄 InfluxDB_eval.csv
├── 📄 InfluxDB.csv
├── 📄 norm_params_eval.json
├── 📄 norm_params_train.json
└── 📄 README.md
```
