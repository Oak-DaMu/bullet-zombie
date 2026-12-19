use csv::ReaderBuilder;
use std::error::Error;
use candle_core::{ Result };
use std::result::Result as StdResult;
use ndarray::Array2;

use crate::normalization::{ Normalization, NormParamsSave };


pub struct HandleCsv;
impl HandleCsv {
    #[allow(unused)]
    pub fn load(path: &str) -> StdResult<Vec<Vec<f32>>, Box<dyn Error>> {
        let mut rdr = ReaderBuilder::new()
            .has_headers(true)
            .from_path(path)?;

        let mut dataset = Vec::new();
        for result in rdr.records() {
            let record = result.map_err(|e| format!(">>> [Da Mu] Say: analysis line Error: {} <<<", e))?;
            let sample: Vec<f32> = record
                .iter()
                .map(|s| s.parse().map_err(|e| format!(">>> [Da Mu] Say: analysis row {} number Error: {} <<<", s, e)))
                .collect::<StdResult<_, _>>()?;
            dataset.push(sample);
        }

        if dataset.is_empty() {
            return Err("CSV file not data".into());
        }

        Ok(dataset)
    }

    #[allow(unused)]
    pub fn get_csv_data_opennor(
        &self,
        fea_size: usize,
        tfs: usize,
        tfe: usize,
        tls: usize,
        tle: usize,
        csv_name: &str,
        csv_type: &str
    ) -> StdResult<(Vec<Vec<f32>>, Vec<Vec<u32>>), Box<dyn Error>> {
        /* load csv */
        let csv: std::result::Result<Vec<Vec<f32>>, Box<dyn Error>> = Self::load(csv_name);

        /* handle csv */
        let mut sample: Vec<Vec<f32>> = Vec::new();
        let mut class: Vec<Vec<u32>> = Vec::new();
        match csv {
            Ok(c) => {
                for i in c {
                    let class_vec: Vec<u32> = i[tls..tle].iter().map(|&x| x as u32).collect();
                    sample.push(i[tfs..tfe].to_vec());
                    class.push(class_vec);
                }
            }
            Err(e) => {
                println!(">>> [Da Mu] Say: load csv Error: {} <<<", e);
            }
        }
        assert_eq!(
            &sample.len(),
            &class.len(),
            "sample and class length must be equal"
        );
        println!(">>> [Da Mu] Say: csv data len: {:#?}, {:#?} <<<", &sample.len(), &class.len());

        /* Z-score handle */
        let flat_sample: Vec<f32> = sample.clone().into_iter().flatten().collect();
        let shape: (usize, usize) = (sample.len(), fea_size);
        let data: ndarray::ArrayBase<ndarray::OwnedRepr<f32>, ndarray::Dim<[usize; 2]>, f32> =
            Array2::from_shape_vec(shape, flat_sample).unwrap();
        let normalized: ndarray::ArrayBase<ndarray::OwnedRepr<f32>, ndarray::Dim<[usize; 2]>, f32> =
            Normalization::z_score(data.clone());
        let normalized_vec: Vec<Vec<f32>> = normalized
            .axis_iter(ndarray::Axis(0))
            .map(|row| row.to_vec())
            .collect();
        assert_eq!(
            &normalized_vec.len(),
            &class.len(),
            "normalized_vec and class length must be equal"
        );
        println!(">>> [Da Mu] Say: normalized: {:#?} <<<", normalized_vec.len());
        println!(">>> [Da Mu] Say: class: {:#?} <<<", class.len());

        /* Z-score save fingerprint */
        let (_train_norm_data, (train_means, train_stds)) =
            Normalization::z_score_with_params(data);
        println!(">>> [Da Mu] Say: Z-score Fingerprint mean: {:?} <<<", train_means);
        println!(">>> [Da Mu] Say: Z-score Fingerprint SD: {:?} <<<", train_stds);

        let norm_params: NormParamsSave =
            NormParamsSave {
                means: train_means,
                stds: train_stds,
            };

        let file: String = format!("norm_params_{}.json", csv_type);
        norm_params.save(&file)?;

        Ok((normalized_vec, class))

    }

    #[allow(unused)]
    pub fn get_csv_data_fingerprint(
        &self,
        tfs: usize,
        tfe: usize,
        tls: usize,
        tle: usize,
        csv_name: &str,
    ) -> Result<Vec<f32>> {
        /* load csv */
        let csv: std::result::Result<Vec<Vec<f32>>, Box<dyn Error>> =
            Self::load(csv_name);
        let mut sample: Vec<Vec<f32>> = Vec::new();
        let mut class: Vec<Vec<u32>> = Vec::new();
        match csv {
            Ok(c) => {
                for i in c {
                    let class_vec: Vec<u32> = i[tls..tle].iter().map(|&x| x as u32).collect();
                    sample.push(i[tfs..tfe].to_vec());
                    class.push(class_vec);
                }
            }
            Err(e) => {
                println!(">>> [Da Mu] Say: load csv Error: {} <<<", e);
            }
        }
        println!(">>> [Da Mu] Say: csv data len: {:#?}, {:#?} <<<", sample.len(), class.len());

        let flat_sample: Vec<f32> = sample.into_iter().flatten().collect();

        Ok(flat_sample)
    }
}
