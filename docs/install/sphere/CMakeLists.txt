# Пробная программа 2: проверка библиотеки VTK.
cmake_minimum_required(VERSION 3.20)
project(sphere CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(VTK REQUIRED COMPONENTS
  CommonCore        # vtkNew
  FiltersSources    # vtkSphereSource — шар
  InteractionStyle  # вращение мышью
  RenderingCore     # маппер, актор, сцена, окно
  RenderingOpenGL2  # рисование через видеокарту
)

add_executable(sphere main.cc)
target_link_libraries(sphere PRIVATE ${VTK_LIBRARIES})

# Эта строка подключает реализации классов VTK для видеокарты. Без неё
# ошибок при сборке нет, но рисовать нечем: окно не откроется, а программа
# молча завершится.
vtk_module_autoinit(TARGETS sphere MODULES ${VTK_LIBRARIES})
