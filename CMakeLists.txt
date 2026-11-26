# Сборка «Строения молекул».
#
#   cmake -B build -G Ninja                        настроить
#   cmake -B build -G Ninja -DMOLCORE=mock         ... на заглушке ядра
#   cmake -B build -G Ninja -DMOLCORE=core         ... на настоящем ядре
#   cmake --build build                            собрать
#   ctest --test-dir build                         прогнать проверки
#
# Запускать из оболочки MINGW64, которую ставит MSYS2: только там в PATH
# лежит тот g++, которым собрана VTK из пакета pacman.
#
# Кто что видит:
#
#   include/chem/   API — общее. Подключается как "chem/api.h".
#   core/, mock/    реализации API. Их внутренние заголовки ("core/text.h")
#                   нужны только самой реализации и её проверкам.
#   app/            программа. Из ядра ей можно только "chem/...".
#
# Пути в #include пишутся от корня проекта — так требует Google C++ Style
# Guide. Поэтому корень виден всем целям, и границу между программой и ядром
# проверяет не компилятор, а tools/style.ps1: программе нельзя подключать
# "core/..." и "mock/...".
#
# Каталоги и файлы, которых ещё нет, сборка пропускает: пока не написана
# программа, собираются только ядро, заглушка и проверки, и VTK не нужна;
# пока не написано ядро — только заглушка и проверка API.

cmake_minimum_required(VERSION 3.20)
project(molview LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# Исходники в UTF-8, и русские строки должны остаться UTF-8 после компиляции.
add_compile_options(-Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8)

# Исключения C++ по Google C++ Style Guide не используются. Ядру и проверкам
# флаг -fno-exceptions не даёт написать throw или try даже случайно. Программе
# его поставить нельзя: внутри шаблонов VTK есть try, — там то же самое
# проверяет tools/style.ps1.
set(NO_EXCEPTIONS -fno-exceptions)

# По умолчанию — заглушка: настоящее ядро ещё пишется. Значение запоминается
# в каталоге сборки: чтобы сменить его, настройте заново с -DMOLCORE=...
set(MOLCORE mock CACHE STRING "Реализация API ядра: core или mock")
set_property(CACHE MOLCORE PROPERTY STRINGS core mock)
option(MOLVIEW_APP "Собирать оконную программу (нужна VTK)" ON)

# ── ядро и заглушка ─────────────────────────────────────────────────────
# Каждая реализация API — своя библиотека: core — настоящее ядро, mock —
# заглушка. Собирается каждая, у которой уже есть исходники: так проверки
# частей ядра работают, даже пока программа собрана на заглушке.
function(add_chem_library name)
    file(GLOB sources CONFIGURE_DEPENDS ${name}/*.cc)
    if(sources)
        add_library(${name} STATIC ${sources})
        target_compile_options(${name} PRIVATE ${NO_EXCEPTIONS})
        target_include_directories(${name} PUBLIC include ${CMAKE_SOURCE_DIR})
    endif()
endfunction()
add_chem_library(core)
add_chem_library(mock)

# Программа и проверка API работают с той реализацией, что выбрана в MOLCORE.
if(NOT MOLCORE STREQUAL "core" AND NOT MOLCORE STREQUAL "mock")
    message(FATAL_ERROR "MOLCORE должно быть core или mock, а не «${MOLCORE}»")
endif()
if(NOT TARGET ${MOLCORE})
    message(FATAL_ERROR "В каталоге ${MOLCORE}/ ещё нет исходников. "
                        "Соберите на заглушке: cmake -B build -DMOLCORE=mock")
endif()
message(STATUS "Реализация ядра: ${MOLCORE}")
# chem — другое имя выбранной реализации: программа и проверка API
# подключают chem и не знают, core это или mock.
add_library(chem ALIAS ${MOLCORE})

# ── оконная программа ───────────────────────────────────────────────────
file(GLOB APP_SRC CONFIGURE_DEPENDS app/*.cc)
if(MOLVIEW_APP AND NOT APP_SRC)
    message(STATUS "Программы (app/) ещё нет — собираются только ядро и проверки")
elseif(MOLVIEW_APP)
    find_package(VTK REQUIRED COMPONENTS
        CommonCore              # vtkNew, массивы
        CommonDataModel         # vtkMolecule
        CommonTransforms        # vtkTransform — поворот лепестков орбиталей
        DomainsChemistry        # vtkMoleculeMapper: шары и связи
        DomainsChemistryOpenGL2
        FiltersSources          # vtkSphereSource, vtkArcSource
        InteractionStyle        # вращение мышью
        RenderingCore
        RenderingFreeType       # текст подписей
        RenderingOpenGL2
        RenderingUI             # окно VTK внутри окна Windows
    )

    add_executable(molview WIN32 ${APP_SRC} app/molview.rc)
    # UNICODE — все функции Windows в «широком» варианте (с окончанием W)
    target_compile_definitions(molview PRIVATE UNICODE _UNICODE NOMINMAX)
    target_link_libraries(molview PRIVATE chem ${VTK_LIBRARIES} comctl32 gdi32 user32)
    # точка входа — wWinMain с широкими строками
    target_link_options(molview PRIVATE -municode)

    # БЕЗ ЭТОЙ СТРОКИ БУДЕТ ЧЁРНЫЙ ЭКРАН: она подключает реализации классов
    # VTK под OpenGL. Ошибок при этом нет — просто ничего не рисуется.
    vtk_module_autoinit(TARGETS molview MODULES ${VTK_LIBRARIES})
endif()

# ── проверки ────────────────────────────────────────────────────────────
enable_testing()

# Проверка tests/<name>.cc, собранная с библиотекой library.
function(add_check name library)
    add_executable(${name} tests/${name}.cc)
    target_link_libraries(${name} PRIVATE ${library})
    target_compile_options(${name} PRIVATE ${NO_EXCEPTIONS})
    target_link_options(${name} PRIVATE -static -static-libgcc -static-libstdc++)
    # рабочий каталог — корень проекта: там лежит data/
    add_test(NAME ${name} COMMAND ${name} WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
endfunction()

# Проверка API проходит на любой реализации — на той, что выбрана.
add_check(apitest chem)

# Проверки настоящего ядра, каждая — когда её файл уже написан: строки
# (шаг 1), чтение таблиц и поиск (шаг 3), правила Гиллеспи и геометрия
# (шаг 5), сверка всей таблицы с опытом (шаг 7). Они подключают внутренние
# заголовки ядра ("core/...") и печатают таблицы, которые можно взять в
# недельный отчёт.
if(TARGET core)
    foreach(name texttest readtest vseprtest tabletest)
        if(EXISTS ${CMAKE_SOURCE_DIR}/tests/${name}.cc)
            add_check(${name} core)
        endif()
    endforeach()
endif()
