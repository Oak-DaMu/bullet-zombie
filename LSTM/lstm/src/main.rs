use lstm::{ BulletzombieNetConfLSTM, BulletzombieTrainConfLSTM, BulletzombieCSVConfLSTM, BulletzombieNetworkLSTM };
use candle_core::{ DType, Device, Tensor };
use candle_nn::{ VarBuilder, VarMap, var_builder::SimpleBackend };
use std::{ error::Error, println };
use crate::csv::HandleCsv;

pub mod csv;
pub mod normalization;


fn main() -> Result<(), Box<dyn Error>> {
    println!("Hello, Da Mu!");

    let device: Device = match Device::new_cuda(0) {
        Ok(device) => {
            println!(">>> [Da Mu] Say: Successfully created CUDA device 0 <<<");
            device
        }
        Err(_) => {
            println!(">>> [Da Mu] Say: CUDA device 0 not available, using CPU <<<");
            Device::Cpu
        }
    };
    let t_conf: BulletzombieTrainConfLSTM = BulletzombieTrainConfLSTM::default();
    let n_conf: BulletzombieNetConfLSTM = BulletzombieNetConfLSTM::default();
    let cc: BulletzombieCSVConfLSTM = BulletzombieCSVConfLSTM::default();
    let varmap: VarMap = VarMap::new();
    let vb: candle_nn::var_builder::VarBuilderArgs<'_, Box<dyn SimpleBackend>> = VarBuilder::from_varmap(&varmap, DType::F32, &device);
    let net: BulletzombieNetworkLSTM = match BulletzombieNetworkLSTM::new(n_conf.input_size, n_conf.hidden_size, n_conf.label_size, t_conf.pred_len, vb) {
        Ok(net) => net,
        Err(e) => {
            eprintln!("Failed to create LSTM network: {}", e);
            std::process::exit(1);
        }
    };
    let batch: std::result::Result<(Vec<Vec<f32>>, Vec<Vec<u32>>), Box<dyn Error>> =
        HandleCsv.get_csv_data_opennor(cc.csv_fea_size, cc.csv_fea_start, cc.csv_fea_end, cc.csv_lab_start, cc.csv_lab_end, "InfluxDB.csv", "train");
    /* Randomly select a sample ratio of 80/20 */
    let batch_eval: std::result::Result<(Vec<Vec<f32>>, Vec<Vec<u32>>), Box<dyn Error>> =
        HandleCsv.get_csv_data_opennor(cc.csv_fea_size, cc.csv_fea_start, cc.csv_fea_end, cc.csv_lab_start, cc.csv_lab_end, "InfluxDB_eval.csv", "eval");
    let (nor, cla) = batch?;
    let (nor_eval, cla_eval) = batch_eval?;
    let flat_nor: Vec<f32> = nor.clone().into_iter().flatten().collect();
    let flat_nor_eval: Vec<f32> = nor_eval.clone().into_iter().flatten().collect();
    let flat_cla: Vec<u32> = cla.clone().into_iter().flatten().collect();
    let flat_cla_eval: Vec<u32> = cla_eval.clone().into_iter().flatten().collect();

    // Dimension Three for LSTM: [samples, seq_len, fea_dim]
    let x_tra: Tensor = Tensor::from_vec(flat_nor, (t_conf.train_samples, t_conf.seq_len, t_conf.fea_dim), &device)?;
    let x_eval: Tensor = Tensor::from_vec(flat_nor_eval, (t_conf.eval_samples, t_conf.seq_len, t_conf.fea_dim), &device)?;
    // Dimension One for LSTM: [samples]
    let flat_cla_f32: Vec<f32> = flat_cla.iter().map(|&x| x as f32).collect();
    let flat_cla_eval_f32: Vec<f32> = flat_cla_eval.iter().map(|&x| x as f32).collect();
    let y_tra: Tensor = Tensor::from_vec(flat_cla_f32, (t_conf.train_samples, n_conf.label_size * t_conf.pred_len), &device)?;    // 40 samples
    let y_eval: Tensor = Tensor::from_vec(flat_cla_eval_f32, (t_conf.eval_samples, n_conf.label_size * t_conf.pred_len), &device)?;   // 9 samples


    println!("[Da Mu] Say: x_tra data: {:?}", x_tra);
    println!("[Da Mu] Say: y_tra data: {:?}", y_tra);
    println!("[Da Mu] Say: x_eval data: {:?}", x_eval);
    println!("[Da Mu] Say: y_eval data: {:?}", y_eval);

    /* Training Model */
    let _ = net.train(
        varmap,
        x_tra,
        y_tra,
        x_eval,
        y_eval,
        t_conf.eval_step,
        t_conf.loos_stop,
        t_conf.lr,
        t_conf.epochs,
        t_conf.seq_len,
        t_conf.batch_size,
        t_conf.batch_size_eval,
    )?;

    Ok(())
}
