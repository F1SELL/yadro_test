#pragma once

#include <cstdint>

namespace tape_sort {

class ITape {
 public:
  virtual ~ITape() = default;

  // Чтение элемента под магнитной головкой
  virtual int32_t Read() const = 0;

  // Запись элемента под магнитной головкой
  virtual void Write(int32_t value) = 0;

  // Сдвиг ленты вперед
  virtual void MoveNext() = 0;

  // Сдвиг ленты назад
  virtual void MovePrev() = 0;

  // Перемотка в самое начало
  virtual void Rewind() = 0;

  // Проверка, находится ли головка на валидной позиции
  virtual bool IsValid() const = 0;
};

}  // namespace tape_sort