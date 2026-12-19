use candle_core::{ D, Error as CandleError, Result as CandleResult, Tensor };
use candle_nn::{ Init, VarBuilder, ops };
use ndarray::Array2;
use serde::{ Deserialize, Serialize };
use std::path::Path;
use std::fs;

pub type NormParams = ( Vec<f32>, Vec<f32> );

const FEATURE_DIM: usize = 4;


/* Norm Fingerprint */
#[allow(unused)]
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct NormParamsSave {
    pub means: Vec<f32>,
    pub stds: Vec<f32>,
}
impl NormParamsSave {
    #[allow(unused)]
    pub fn save(&self, path: &str) -> Result<(), Box<dyn std::error::Error>> {
        let json = serde_json::to_string_pretty(self)?;
        fs::write(path, json)?;
        Ok(())
    }

    #[allow(unused)]
    pub fn load(file_path: &str) -> Result<Self, CandleError> {
        if !Path::new(file_path).exists() {
            return Err(CandleError::Msg(format!(
                "---Not Z-score Fingerprint File JSON: {}",
                file_path
            )));
        }
        let json_str = fs::read_to_string(file_path).map_err(|e| {
            CandleError::Msg(format!("---Load Z-score Fingerprint File Failure: {}", e))
        })?;
        let params: NormParamsSave = serde_json::from_str(&json_str).map_err(|e| {
            CandleError::Msg(format!(
                "---Analysis Z-score Fingerprint File Failure: {}",
                e
            ))
        })?;
        if params.means.len() != FEATURE_DIM || params.stds.len() != FEATURE_DIM {
            return Err(CandleError::Msg("---Number Of Features".into()));
        }
        println!("---from {} loading:", file_path);

        Ok(params)
    }
}


/* Z-score Norm */
pub struct Normalization;
impl Normalization {
    #[allow(unused)]
    pub fn z_score(mut data: Array2<f32>) -> Array2<f32> {
        for mut col in data.columns_mut() {
            let mean: f32 = col.mean().unwrap_or(0.0);
            let std_dev: f32 = col.std(0.0);
            const STD_THRESHOLD: f32 = 1e-10;
            if std_dev > STD_THRESHOLD {
                col.mapv_inplace(|x| (x - mean) / std_dev);
            }
        }
        data
    }

    #[allow(unused)]
    pub fn z_score_with_params(mut data: Array2<f32>) -> (Array2<f32>, NormParams) {
        let n_cols = data.ncols();
        let mut means: Vec<f32> = Vec::with_capacity(n_cols);
        let mut stds: Vec<f32> = Vec::with_capacity(n_cols);

        for mut col in data.columns_mut() {
            let mean: f32 = col.mean().unwrap_or(0.0);
            let std_dev: f32 = col.std(0.0);
            const STD_THRESHOLD: f32 = 1e-10;

            means.push(mean);
            stds.push(if std_dev > STD_THRESHOLD {
                std_dev
            } else {
                1e-10
            });

            if std_dev > STD_THRESHOLD {
                col.mapv_inplace(|x| (x - mean) / std_dev);
            }
        }

        (data, (means, stds))
    }
}


/* Layer Norm */
#[allow(unused)]
#[derive(Debug)]
pub struct LayerNormalization {
    weight: Tensor,
    bias: Tensor,
    eps: f64,
    data_format: String,
}
impl LayerNormalization {
    pub fn new(vb: VarBuilder, size: usize, eps: f64, data_format: &str) -> CandleResult<Self> {
        if !["channels_last", "channels_first"].contains(&data_format) {
            return Err(CandleError::Msg(format!(
                "data_format type {} not surpose",
                data_format
            )));
        }
        let weight: Tensor = vb.get_with_hints(size, "weight", Init::Const(1.))?;
        let bias: Tensor = vb.get_with_hints(size, "bias", Init::Const(0.))?;

        Ok(Self {
            weight,
            bias,
            eps,
            data_format: data_format.to_string(),
        })
    }

    pub fn forward(&self, x: &Tensor) -> CandleResult<Tensor> {
        match self.data_format.as_str() {
            "channels_last" => Ok(ops::layer_norm(
                x,
                &self.weight,
                &self.bias,
                self.eps as f32,
            )?),
            "channels_first" => {
                let mean: Tensor = x.mean_keepdim(1)?;
                let standard: Tensor = x
                    .broadcast_sub(&mean)?
                    .powf(2.0)?
                    .mean_keepdim(1)?
                    .affine(1.0, self.eps)?
                    .sqrt()?;
                let x: Tensor = x.broadcast_sub(&mean)?.broadcast_div(&standard)?;
                let x: Tensor = x
                    .broadcast_mul(&self.weight.unsqueeze(D::Minus1)?.unsqueeze(D::Minus1)?)?
                    .broadcast_add(&self.bias.unsqueeze(D::Minus1)?.unsqueeze(D::Minus1)?)?;
                Ok(x)
            }
            _ => Err(CandleError::Msg(format!(
                "data_format type {} not surpose",
                self.data_format
            ))),
        }
    }
}


/* RMS Norm */
#[derive(Debug)]
#[allow(unused)]
pub struct RMSNorm {
    weight: Tensor,
    eps: Tensor,
}
#[allow(unused)]
impl RMSNorm {
    pub fn new(vb: VarBuilder, eps: f32, dim: usize) -> CandleResult<Self> {
        let weight: Tensor = vb.get_with_hints(dim, "weight", Init::Const(1.0))?;
        let eps: Tensor = Tensor::new(eps, vb.device())?;

        Ok(Self { weight, eps })
    }

    pub fn forward(&self, x: &Tensor) -> CandleResult<Tensor> {
        let mean: Tensor = x.powf(2.0)?.mean(D::Minus1)?;
        let rms: Tensor = mean
            .broadcast_add(&self.eps)?
            .sqrt()?
            .unsqueeze(D::Minus1)?;
        let x_norm: Tensor = x.broadcast_div(&rms)?;
        let x_norm: Tensor = x_norm.broadcast_mul(&self.weight)?;

        Ok(x_norm)
    }
}


