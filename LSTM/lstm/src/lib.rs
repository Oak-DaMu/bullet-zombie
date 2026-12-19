use candle_core::{ IndexOp, Result, Tensor, Device};
use candle_nn::{ LSTM, lstm, LSTMConfig, RNN, AdamW, Linear, Module, Optimizer, VarBuilder, VarMap, linear, loss };

use crate::dataset::{ LSTMDataset, DataLoader };
use crate::plotters::plot_loss_curves;

pub mod dataset;
pub mod plotters;


#[derive(Debug, Clone)]
pub struct BulletzombieNetConfLSTM {
    pub input_size: usize,
    pub hidden_size: usize,
    pub label_size: usize,
}
impl BulletzombieNetConfLSTM {
    pub fn default() -> Self {
        Self {
            input_size: 2,  // -> fea_dim: 2
            hidden_size: 16,
            label_size: 3,  // -> label_size: 3
        }
    }
}

#[derive(Debug, Clone)]
pub struct BulletzombieTrainConfLSTM {
    pub lr : f64,
    pub fea_dim: usize,
    pub seq_len : usize,
    pub pred_len : usize,
    pub epochs : usize,
    pub loos_stop: f32,
    pub batch_size: usize,
    pub batch_size_eval: usize,
    pub eval_step: usize,
    pub train_samples: usize,
    pub eval_samples: usize,
}
impl BulletzombieTrainConfLSTM {
    pub fn default() -> Self {
        Self {
            lr : 1e-3,
            fea_dim: 2,   // One time dimension + One feature data = [[time, feature], [time, feature], ...]
            seq_len : 20,   // Past data for 20 consecutive step.
            pred_len : 1,   // Predict data for 1 step.
            epochs : 500,   // Train for 500 epochs.
            loos_stop: 0.1200,   // Stop training when the loss is less than 0.4000.
            eval_step: 10,   // Evaluate training loss every 10 steps.
            batch_size: 6,   // Feature total 801 rows. With stride 20, yields 40 samples. 40 / 6 = 6 batches per epoch (4 samples dropped).
            batch_size_eval: 1,   // Feature total 198 rows. With stride 20, yields 9 samples. 9 / 1 = 9 batches per epoch (0 samples dropped).
            train_samples: 40,   // Total training samples.
            eval_samples: 9,   // Total evaluation samples.
        }
    }
}

#[derive(Debug, Clone)]
pub struct BulletzombieCSVConfLSTM {
    pub csv_fea_size: usize,
    pub csv_fea_start: usize,
    pub csv_fea_end: usize,
    pub csv_lab_start: usize,
    pub csv_lab_end: usize,
}
impl BulletzombieCSVConfLSTM {
    pub fn default() -> Self {
        Self {
            csv_fea_size: 2,
            csv_fea_start: 0,
            csv_fea_end: 2,
            csv_lab_start: 2,
            csv_lab_end: 5,
        }
    }
}

#[derive(Debug, Clone)]
#[allow(unused)]
pub struct BulletzombieNetworkLSTM {
    lstm: LSTM,
    decoder: Linear, 
}
#[allow(unused)]
impl BulletzombieNetworkLSTM {
    pub fn new(input_size: usize, hidden_size: usize, label_size: usize, pred_len: usize, vb: VarBuilder) -> Result<Self> {
        let lstm_config: LSTMConfig = LSTMConfig {
            ..Default::default()
        };

        Ok(Self {
            lstm: lstm(input_size, hidden_size, lstm_config, vb.pp("lstm"))?,
            decoder: linear(hidden_size, label_size * pred_len, vb.pp("decoder"))?,
        })
    }

    pub fn forward(&self, xs: &Tensor, train: bool) -> Result<Tensor> {
        let (batch_size, seq_len, _) = xs.dims3()?;
        let device: &Device = xs.device();
        
        let mut state: candle_nn::rnn::LSTMState = self.lstm.zero_state(batch_size)?;

        for t in 0..seq_len {
            // [batch, 1, input_size] -> [batch, input_size]
            let x_t: Tensor = xs.i((.., t, ..))?.contiguous()?;;
            
            state = self.lstm.step(&x_t, &state)?;
        }

        let h: Tensor = state.h().squeeze(1)?;

        self.decoder.forward(&h)
    }

    pub fn train(
        &self,
        vm: VarMap,
        x_train: Tensor,
        y_train: Tensor,
        x_eval: Tensor,
        y_eval: Tensor,
        eval_step: usize,
        loos_stop: f32,
        lr: f64,
        epochs: usize,
        seq_len: usize,
        batch_size: usize,
        batch_size_eval: usize,
    ) -> Result<()> {

        let mut train_loader: DataLoader<'_> = DataLoader::new(
            LSTMDataset::new(x_train, y_train)?, 
            batch_size, 
            true
        )?;
        let mut eval_loader: DataLoader<'_> = DataLoader::new(
            LSTMDataset::new(x_eval, y_eval)?, 
            batch_size_eval,
            false
        )?;

        let mut optimizer: AdamW = AdamW::new_lr(vm.all_vars(), lr)?;

        let mut global_step: usize = 0;
        let mut last_loss: f32 = 1000000000.0;

        let mut train_loss_vec: Vec<f32> = Vec::new();
        let mut eval_loss_vec: Vec<f32> = Vec::new();
        let mut accuracy_vec: Vec<f32> = Vec::new();

        let mut stop_early: bool = false;
        
        for epoch in 0..epochs {
            if stop_early { break; }

            train_loader.reset()?;

            for batch in &mut train_loader {
                let (x_batch, y_batch) = batch?;
                
                let (batch_size, seq_len, _) = x_batch.dims3()?;
                let logits: Tensor = self.forward(&x_batch, true)?;
                
                let loss: Tensor = loss::binary_cross_entropy_with_logit(&logits, &y_batch)?;
                
                optimizer.backward_step(&loss)?;


                // ======= evaluate training loss =======
                global_step += 1;

                if global_step % eval_step == 0 {
                    let mut eval_loss_sum: f32 = 0.0;
                    let mut eval_count: i32 = 0;

                    let mut correct_sum: f32 = 0.0;
                    let mut elem_total:  f32 = 0.0;

                    let _loss: f32 = loss.to_scalar::<f32>()?;

                    eval_loader.reset()?; 

                    /* evaluate evaluation loss */
                    for batch_eval in &mut eval_loader {
                        let (x_batch_eval, y_batch_eval) = batch_eval?;
                        
                        let _logits_eval: Tensor = self.forward(&x_batch_eval, false)?;
                        
                        let _loss_eval: Tensor = loss::binary_cross_entropy_with_logit(&_logits_eval, &y_batch_eval)?;
                        let eval_loss_: f32 = _loss_eval.to_scalar::<f32>()?;

                        eval_loss_sum += eval_loss_;
                        eval_count += 1;

                        let pred: Tensor = _logits_eval.gt(0.0f32)?.to_dtype(candle_core::DType::F32)?;
                        let correct: Tensor = pred.eq(&y_batch_eval)?.to_dtype(candle_core::DType::F32)?;
                        correct_sum += correct.sum_all()?.to_scalar::<f32>()?;
                        elem_total  += y_batch_eval.elem_count() as f32;
                    }

                    if eval_count == 0 {
                        continue;
                    };

                    let avg_eval_loss: f32 = eval_loss_sum / eval_count as f32;

                    let accuracy: f32 = if elem_total > 0.0 { correct_sum / elem_total } else { 0.0 };

                    eval_loss_vec.push(avg_eval_loss);

                    if avg_eval_loss < last_loss {
                        last_loss = avg_eval_loss;

                        vm.save("Bulletzombie_eval_model.safetensors")?;
                    }

                    train_loss_vec.push(_loss);

                    accuracy_vec.push(accuracy);

                    plot_loss_curves(&train_loss_vec, &eval_loss_vec, &accuracy_vec, "Bulletzombie_loss_curves.png", "Bulletzombie Loss Curves")?;

                    if avg_eval_loss <= loos_stop {
                        stop_early = true;
                        break;
                    }

                    println!(
                        ">>> [Da Mu] Say: Step {}: Train Loss: {:.6}, Eval Loss: {:.6}, Accuracy: {:.6} <<<",
                        global_step, _loss, avg_eval_loss, accuracy
                    );

                }

            }
        }
        
        Ok(())
    }

}
