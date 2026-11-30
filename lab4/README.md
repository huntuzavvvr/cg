# Лабораторная работа 4 Наложение теней

Вариант 11 — правильный икосаэдр. Выполнено базовое задание: каждый кадр строится карта теней от одного направленного источника. Под фигурой добавлен пол. Для генерации глубины используется Vulkan 1.3 dynamic rendering.

## Запуск

На macOS откройте `Лабораторная 4.command` или выполните в этом каталоге:

```zsh
./build.sh
./run.sh
```

Нужны CMake 3.24+, Apple Command Line Tools, Vulkan SDK и устройство с Vulkan 1.3 и dynamic rendering. По умолчанию SDK берётся из `$HOME/VulkanSDK/1.4.321.0/macOS`; другой путь задаётся через `VULKAN_SDK`. На MoltenVK включается `mutableComparisonSamplers`, необходимый для сравнивающего сэмплера.

В ImGui сохранены параметры камеры, света и материала. Раздел SHADOW MAP содержит `Sun half extent` — половину стороны области ортографической проекции, `Depth bias constant` и `Depth bias slope`. Направление тени меняется полями направления света. Изменять числа можно перетаскиванием или через Ctrl+щелчок.

## Устройство

Исходники находятся в `../common`; CMake задаёт `CG_LAB_LEVEL=4`. Первый проход записывает глубину сцены в текстуру 1024×1024. Его конвейер содержит только `shadow.vert`, `VkPipelineRenderingCreateInfo` и нулевой `renderPass`. Между `vkCmdBeginRendering` и `vkCmdEndRendering` рисуются икосаэдр и пол. Матрица солнца вычисляется как ортографическая проекция, умноженная на LookAt.

Барьер переводит карту из depth attachment в layout для чтения. Основной проход использует `sampler2DShadow` и `VkSampler` с `compareEnable=VK_TRUE`, `compareOp=VK_COMPARE_OP_LESS`. Затенение ослабляет прямой свет, а ambient сохраняется. Перед следующим кадром карта возвращается в layout для записи глубины.

Геометрия и текстура загружаются через staging, как в работе 3. Один динамический uniform-буфер содержит записи икосаэдра и пола с выравниванием по свойствам устройства. Обе модели используют один набор дескрипторов: binding 0 — динамический буфер, binding 1 — текстура альбедо, binding 2 — карта теней со сравнивающим сэмплером. При рисовании каждой модели задаётся её динамическое смещение.

Основные файлы: `../common/application.cpp`, `../common/resources.cpp`, `../common/graphics_internal.cpp`, `../common/shaders/shadow.vert` и `scene.frag`.

## Проверки и отчёт

`build.sh` запускает CTest с проверками геометрии, UV и проекций Vulkan. На Apple M4 Pro проверены тень на полу, смена камеры и солнца, изменение размера окна и освобождение ресурсов. Финальные запуски прошли без ошибок валидации Vulkan.

```zsh
./run.sh --frames 90 --capture output/default.ppm
./run.sh --frames 120 --test-controls --resize-test --capture output/controls.ppm
```

`--test-controls` задаёт второй набор параметров для проверки. Кадры: `output/default.png` и `output/controls.png`.

Отчёт: [PDF](output/pdf/lab4-variant11.pdf), [DOCX](output/documents/lab4-variant11.docx). ФИО и группу нужно заполнить перед сдачей.
