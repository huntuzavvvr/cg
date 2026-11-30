# Лабораторная работа 3 Текстурирование

Вариант 11 — правильный икосаэдр. Выполнено базовое задание: одна текстура альбедо из PNG-файла, процедурные UV, один динамический uniform-буфер и один общий набор дескрипторов. Вершинные и индексные данные загружаются через staging в память с `VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT`.

## Запуск

На macOS откройте `Лабораторная 3.command` или выполните в этом каталоге:

```zsh
./build.sh
./run.sh
```

Нужны CMake 3.24+, Apple Command Line Tools и Vulkan SDK. По умолчанию SDK берётся из `$HOME/VulkanSDK/1.4.321.0/macOS`; другой путь задаётся через `VULKAN_SDK`. CMake загружает зависимости, включая закреплённую версию stb_image.

Управление камерой, направленным светом, ambient и материалом сохранено из работы 2. Поля ImGui редактируются перетаскиванием или через Ctrl+щелчок. Используется одна текстура `../common/assets/checker.png`, поэтому список выбора не требуется.

## Устройство

Исходники находятся в `../common`; CMake задаёт `CG_LAB_LEVEL=3`. PNG декодируется через stb_image. Пиксели переносятся staging-буфером в `VkImage` формата SRGB, затем выполняется переход в layout для чтения шейдером. Сэмплер использует линейную фильтрацию и повторение текстуры. UV вычисляются сферической проекцией с разворачиванием шва внутри треугольника.

В binding 0 находится `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC`, в binding 1 — `VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER`. Запись модели имеет размер 288 байт, шаг выравнивается по `minUniformBufferOffsetAlignment`. Смещение записи передаётся в `vkCmdBindDescriptorSets`; в этой сцене одна модель со смещением 0. Две записи с разными смещениями используются в работе 4, где добавляется обязательный пол. Push-константы не используются.

`resources::deviceBuffer` создаёт GPU-буферы с `TRANSFER_DST`, выполняет `vkCmdCopyBuffer` и барьер между копированием и чтением вершин. На Apple Silicon физическая память общая, но Vulkan-буферы имеют требуемый флаг DEVICE_LOCAL и заполняются командами GPU.

Основные файлы: `../common/application.cpp`, `../common/resources.cpp`, `../common/icosahedron.hpp`, `../common/shaders/scene.vert` и `scene.frag`.

## Проверки и отчёт

`build.sh` запускает CTest: проверяются геометрия, нормали, UV, шов текстуры и матрицы. На Apple M4 Pro проверены текстурирование, смена параметров и изменение размера окна без ошибок валидации Vulkan.

```zsh
./run.sh --frames 90 --capture output/default.ppm
./run.sh --frames 120 --test-controls --resize-test --capture output/controls.ppm
```

`--test-controls` задаёт второй набор параметров для проверки. Кадры: `output/default.png` и `output/controls.png`.

Отчёт: [PDF](output/pdf/lab3-variant11.pdf), [DOCX](output/documents/lab3-variant11.docx). ФИО и группу нужно заполнить перед сдачей.
