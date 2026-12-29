//
// Created by kisly on 05.08.2026.
//

#ifndef PER_ENGINE_MACRO_HPP
#define PER_ENGINE_MACRO_HPP

#if defined(_WIN32)
#if defined(PER_ENGINE_STATIC)
// Для статической сборки (и создания, и использования) макрос должен быть
// пустым
#define PER_ENGINE_API
#else
// Для динамической сборки (DLL)
#if defined(perEngine_EXPORTS)
#define PER_ENGINE_API __declspec(dllexport) // Сборка самой DLL
#else
#define PER_ENGINE_API __declspec(dllimport) // Подключение DLL к приложению
#endif
#endif
#else
// На Linux/macOS для скрытия/экспорта символов используется атрибут visibility
#if defined(__GNUC__) || defined(__clang__)
#if defined(PER_ENGINE_STATIC)
#define PER_ENGINE_API
#else
#if defined(perEngine_EXPORTS)
#define PER_ENGINE_API __attribute__((visibility("default")))
#else
#define PER_ENGINE_API
#endif
#endif
#else
#define PER_ENGINE_API
#endif
#endif

#endif // PER_ENGINE_MACRO_HPP