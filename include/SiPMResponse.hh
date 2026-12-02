#ifndef SIPM_RESPONSE_HH
#define SIPM_RESPONSE_HH

#include <algorithm>
#include <utility>
#include <vector>

using SiPMPDECurve = std::vector<std::pair<double, double>>;

inline double GetSiPMPDE(double lambda_nm) {
  if (lambda_nm < 300 || lambda_nm > 700) return 0.0;
  if (lambda_nm < 400) return 0.15;
  if (lambda_nm < 450) return 0.30;
  if (lambda_nm < 500) return 0.45;
  if (lambda_nm < 550) return 0.35;
  return 0.20;
}

inline double GetSiPMPDE(double wavelengthNm, const SiPMPDECurve& curve) {
  if (curve.empty()) return GetSiPMPDE(wavelengthNm);
  if (wavelengthNm < curve.front().first || wavelengthNm > curve.back().first) return 0.0;

  const auto upper = std::lower_bound(curve.begin(), curve.end(), wavelengthNm,
      [](const auto& sample, double wavelength) { return sample.first < wavelength; });
  if (upper == curve.begin()) return upper->second;
  const auto& [leftWavelength, leftPde] = *(upper - 1);
  const auto& [rightWavelength, rightPde] = *upper;
  const auto fraction = (wavelengthNm - leftWavelength) / (rightWavelength - leftWavelength);
  return leftPde + fraction * (rightPde - leftPde);
}

#endif
