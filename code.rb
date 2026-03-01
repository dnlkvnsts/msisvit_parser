# Программа: Консольный математический анализатор данных

def calculate_factorial(number)
    result = 1
    if number < 0
      return "Ошибка: отрицательное число"
    elsif number == 0
      return 1
    else
      counter = 1
      while counter <= number do
        result *= counter
        counter += 1
      end
    end
    return result
  end
  
  def get_statistics(array)
    sum = 0.0
    count = array.length
    
    for element in array do
      sum = sum + element
    end
    
    mean = sum / count
    variance_sum = 0.0
    
    array.each do |val|
      diff = val - mean
      variance_sum += diff ** 2
    end
    
    variance = variance_sum / count
    std_dev = Math.sqrt(variance)
    
    return mean, std_dev
  end
  
  def process_logic(a, b, flag)
    # Демонстрация логических операторов и битовых операций
    is_valid = (a > 0) && (b != 0)
    is_extreme = (a > 100) || (b < -100)
    
    unless flag
      a = a & 0xFF
      b = b | 0x01
    end
    
    if !is_valid
      result = (a % b) + (a << 1)
    else
      result = (a * b) / (a - b).abs
    end
    
    return result
  end
  
  # --- Основная часть программы (Консольный интерфейс) ---
  
  puts "--- Добро пожаловать в MathAnalyzer v1.0 ---"
  continue_app = true
  
  until continue_app == false do
    puts "\nВыберите действие:"
    puts "1. Вычислить факториал"
    puts "2. Статистика массива"
    puts "3. Логический тест"
    puts "4. Выход"
    print "Введите номер (1-4): "
    
    choice = gets.to_i
    
    case choice
    when 1
      print "Введите целое число: "
      n = gets.to_i
      res = calculate_factorial(n)
      puts "Результат: #{res}"
    when 2
      data = [10.5, 20.0, 15.75, 4.2, 8.9, 33.1]
      m, s = get_statistics(data)
      puts "Среднее: #{m.round(2)}, Отклонение: #{s.round(2)}"
    when 3
      print "Число A: "
      val_a = gets.to_i
      print "Число B: "
      val_b = gets.to_i
      logic_res = process_logic(val_a, val_b, true)
      puts "Результат логики: #{logic_res}"
    when 4
      puts "Завершение работы..."
      continue_app = false
    else
      puts "Неверный ввод. Попробуйте снова."
    end
    
    if continue_app != false
      puts "--------------------------------------"
    end
  end
  
  puts "Программа завершена. Спасибо!"
  # Конец программы
  