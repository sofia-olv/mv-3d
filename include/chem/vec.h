// Векторы в трёхмерном пространстве — общий словарь ядра и программы.
//
// Координаты атомов и направления орбиталей в результате разбора записаны
// через Vec3, поэтому этот заголовок входит в API. Весь код — прямо здесь,
// без .cc: он не принадлежит ни одной реализации ядра.

#ifndef INCLUDE_CHEM_VEC_H_
#define INCLUDE_CHEM_VEC_H_

#include <cmath>

namespace chem {

constexpr double kPi = 3.14159265358979323846;

struct Vec3 {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
};

inline Vec3 operator+(const Vec3& left, const Vec3& right) {
  return Vec3{left.x + right.x, left.y + right.y, left.z + right.z};
}

inline Vec3 operator-(const Vec3& left, const Vec3& right) {
  return Vec3{left.x - right.x, left.y - right.y, left.z - right.z};
}

inline Vec3 operator*(const Vec3& vec, double factor) {
  return Vec3{vec.x * factor, vec.y * factor, vec.z * factor};
}

inline Vec3 operator-(const Vec3& vec) { return Vec3{-vec.x, -vec.y, -vec.z}; }

// Скалярное произведение. Для единичных векторов — косинус угла между ними.
inline double Dot(const Vec3& left, const Vec3& right) {
  return left.x * right.x + left.y * right.y + left.z * right.z;
}

// Векторное произведение: перпендикуляр к обоим векторам.
inline Vec3 Cross(const Vec3& left, const Vec3& right) {
  return Vec3{left.y * right.z - left.z * right.y,
              left.z * right.x - left.x * right.z,
              left.x * right.y - left.y * right.x};
}

inline double Length(const Vec3& vec) { return std::sqrt(Dot(vec, vec)); }

// Вектор того же направления длиной 1. Нулевой остаётся нулевым.
inline Vec3 Normalize(const Vec3& vec) {
  const double length = Length(vec);
  return length < 1e-12 ? vec : vec * (1.0 / length);
}

// Угол между векторами в градусах.
inline double AngleDegrees(const Vec3& first, const Vec3& second) {
  double cosine = Dot(Normalize(first), Normalize(second));
  // из-за округления косинус может чуть-чуть выйти за ±1
  if (cosine > 1) cosine = 1;
  if (cosine < -1) cosine = -1;
  return std::acos(cosine) * 180.0 / kPi;
}

}  // namespace chem

#endif  // INCLUDE_CHEM_VEC_H_
