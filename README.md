# Moss Comp

Простой компрессор с лесным интерфейсом (JUCE, VST3 + Standalone).

## Что нужно один раз
1. Visual Studio Community с нагрузкой "Разработка классических приложений на C++"
2. Git (git-scm.com)
3. CMake (cmake.org) - отметь "Add to PATH" при установке

## Сборка
В папке проекта открой PowerShell:

    cmake -B build
    cmake --build build --config Release

Первая сборка долгая: CMake сам скачает JUCE.

## Установка
Скопируй папку `build\MossComp_artefacts\Release\VST3\Moss Comp.vst3`
в `C:\Program Files\Common Files\VST3\`

В FL Studio: Options -> Manage plugins -> Find installed plugins.
Плагин появится в списке как "Moss Comp" (Effects).

Для быстрой проверки без DAW есть Standalone-версия:
`build\MossComp_artefacts\Release\Standalone\Moss Comp.exe`
