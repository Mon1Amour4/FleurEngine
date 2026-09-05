# Vulkan: список рефакторинга

Дата анализа: 2026-09-05. Основание: статическое чтение кода, без запуска Vulkan validation.
Это список предложений для последовательного обсуждения, а не утверждённый план реализации.
Стабильные номера сохраняем. По мере работы обновляем статус и записываем принятое решение рядом с пунктом.

## 1. Контракт начала кадра — bool согласован и реализован; остальные проверки открыты

- [x] Решить, кто пропускает отрисовку: Application::Run условно вызывает Scene::Submit и EndFrame.
- [x] Выбрать возвращаемое значение на каждой границе: [[nodiscard]] bool от impl через backend/IRenderer/Renderer до Application.
- [x] В основном цикле не вызывать Draw/EndFrame при false из BeginFrame. Дополнительные внутренние проверки состояния остаются отдельным улучшением.
- [ ] Фатальные ошибки обрабатывать отдельно от обычного пропуска.
- [ ] Определить судьбу накопленных debug/overlay команд при пропуске кадра.
- [ ] Сохранять CPU-обновления света при пропуске: ConsumeFrameData уже потребляет dirty-состояние до BeginFrame.
- [ ] Проверить сценарии resize, acquire out-of-date, отсутствие готовых проходов, ошибка fence и повторный BeginFrame.

Текущая цепочка:
Application::Run (Application.cpp:273) → Lux::Renderer::BeginFrame (Lux.cpp:132)
→ IRenderer::BeginFrame (IRenderer.hpp:80) → vk::backend::BeginFrame (Renderer_Vulkan.cpp:100)
→ backend::impl::beginFrame (Renderer_Vulkan.cpp:1284).
Все перечисленные методы возвращают bool с [[nodiscard]].
Application вызывает Scene::Submit и Renderer::EndFrame только при true; код после этого блока выполняется и при false.
OpenGL возвращает true после подготовки кадра, включая очистку/skybox без geometry program.
Обновление света в Renderer по-прежнему выполняется перед BeginFrame бэкенда; его синхронизация рассматривается в пункте 3.
IRenderer — интерфейс вызова, а не дополнительный объект в цепочке.

Рассмотренные варианты (выбран первый):
1. Статус до Application: приложение условно вызывает Submit/EndFrame, остальные обновления продолжаются.
2. bool/статус до Renderer, наружу void: Renderer хранит состояние и подавляет Draw/EndFrame при пропуске. Scene::Submit всё равно обходит сцену.
3. void и состояние внутри Vulkan: backend сам делает frame-зависимые вызовы безопасными при пропуске. Публичный API не меняется; нужна единая защита всех путей записи.

bool отвечает только на «началась ли запись кадра». Сам по себе bool не решает восстановление swapchain,
фатальные ошибки и освобождение уже приобретённого изображения. Проверки готовности проходов желательно делать до acquire.
Пропуск визуального кадра не означает пропуск симуляции, ввода и обработки событий.

## 2. Владение и уничтожение GPU-ресурсов
- [ ] Освобождать G-buffer до device и memory tracker.
- [ ] Освобождать global texture descriptor allocator и layout.
- [ ] Обеспечить освобождение при частично завершённой инициализации.
- [ ] Убрать зависимость корректности от длинного ручного списка reset в деструкторе.

## 3. Покадровые изменяемые данные
- [ ] Перенести GPU-запись point lights после ожидания соответствующего кадра; хранить данные по кадрам.
- [ ] Аналогично проверить и организовать матрицы point shadows; проверить skybox UBO.
- [ ] Разделить получение CPU-состояния и его загрузку в безопасный GPU-буфер.

## 4. Descriptor allocator и writer
- [ ] Заменить allocate(layout, setsCount) на AllocateOne(layout) либо полноценный пакетный API.
- [ ] Обрабатывать все ошибки выделения, а не только переполнение пула.
- [ ] Ввести RAII и явные сроки жизни persistent/transient descriptors.
- [ ] Добавить массивы изображений и array element в существующий DescriptorWriter; убрать повторяющиеся ручные writes.
- [ ] Пересмотреть размеры пулов и их рост.

## 5. Frame scheduler и swapchain
- [ ] Выделить acquire/wait/reset/submit/present и состояние кадра в один компонент.
- [ ] Сохранять различие frame index и swapchain image index.
- [ ] Обрабатывать out-of-date/suboptimal и результат present согласованно.
- [ ] Владение image views передать FVkSwapchain; удалить неиспользуемые параметры Recreate.
- [ ] Проверить maxImageCount == 0, фактическое число images, нулевой extent и разные queue families.

## 6. Render targets и resize
- [ ] Объединить пересоздание G-buffer, depth и зависимого MSAA target.
- [ ] Использовать фактический extent swapchain; переписывать descriptors после смены views.
- [ ] Отделить смену cascade count от resize окна.
- [ ] Пересматривать pipeline при изменении формата/числа samples.

## 7. Texture registry
- [x] SetLayout скрыт в private; доступ только у UploadTexture/TransitionTextureNow. Публичный переход — TransitionTo.
- [x] FVkTexture::Create/Recreate автоматически создают основной view; CreateImageView скрыт. Ошибки создания освобождают частичные ресурсы и бросают исключение. Дополнительные views создаются явно и инвалидируются при Recreate.
- [ ] Разделить AssetID, TextureHandle и DescriptorSlot.
- [ ] Централизовать fallback, reserved slots, проверки вместимости и поиск текстур.
- [ ] Реализовать RemoveTexture и отложенное переиспользование слотов после завершения GPU-работы.
- [ ] Сохранить FVkTextureDesc/TextureContext/UploadContext как основу.

## 8. Geometry storage
- [ ] Выделить регистрацию моделей, vertex/index ranges и вспомогательные массивы.
- [ ] Возвращать диапазон данных при загрузке вместо внешнего вычисления курсора.
- [ ] Реализовать освобождение после UnregisterModel, рост и повторное использование памяти.

## 9. Подготовка draw lists
- [ ] Вынести CPU-подготовку списков из backend::impl.
- [ ] Сортировать прозрачные объекты один раз после сбора, по глубине камеры с учётом трансформаций.
- [ ] Сократить временные выделения и повторные загрузки матриц в drawModel.

## 10. Проходы и их зависимости
- [ ] Выделить shadow, G-buffer, lighting и transparent passes с явными входами.
- [ ] Общие scene descriptors создавать независимо от Opaque pass; локальными владеет проход/его ресурсный компонент.
- [ ] Проверять совместимость общих shader layouts и готовность последовательности проходов.
- [ ] Передавать узкий RecordContext вместо backend::impl&.
- [ ] Согласовать включение skybox/floor/debug/overlay в актуальную последовательность проходов.

## 11. FVkBuffer и memory API
- [x] Map/Unmap скрыты в private; MappedMemory удалён. Публичная запись только через Write/Append.
- [x] Write(data, sizeBytes, offsetBytes) расширяет курсор; Append(data, count) учитывает stride и возвращает смещение в байтах. Курсор остаётся в FVkBuffer; ResetCursor не очищает память.
- [x] Проверять диапазон и переполнение до записи в Debug/Release; vkMapMemory проверять через VK_CHECK. Ошибка не изменяет курсор. Добавлены короткие комментарии и обновлены места вызова.
- [x] Init проверяет входные параметры и либо создаёт буфер, либо освобождает частично созданные ресурсы и бросает исключение. Map не повторяет проверку готовности handles.
- [ ] Ввести BufferDesc и назначение памяти upload/device-local/readback.
- [ ] Позднее отделить статистику FVkMemoryTracker от allocator.

## 12. Владение низкоуровневыми wrappers
- [ ] Запретить копирование CommandPool, CommandBuffer, Pipeline, Swapchain и прочих владельцев handles.
- [ ] Реализовать безопасное перемещение там, где требуется; явно определить семантику FVkFrame.
- [ ] Проверить повторную инициализацию и частичное создание объектов.

## 13. Commands, rendering и barriers
- [ ] Handle возвращать по значению; массивы входов принимать через span.
- [ ] Добавить SetViewportAndScissor(extent).
- [ ] Убрать неоднозначность count == 0 в FBeginRenderingDesc; использовать span attachments.
- [ ] Разделить layout transition и memory dependency, включая одинаковые layouts.
- [ ] Проверить ожидание и ошибки one-shot command buffer; затем рассмотреть пакетную загрузку.

## 14. Shader program и pipeline state
- [ ] Сохранить владение layout/pipelines внутри FVkShaderProgram.
- [ ] Убрать двойное представление colorFormat/colorFormats, нормализовать ключ состояния.
- [ ] Сохранить явный descriptor policy и проверку совместимости; упростить конфигурацию проходов.

## 15. Вспомогательные классы и публичный API
- [ ] Унифицировать создание/запись Skybox, Floor, DebugDraw, OverlayPass.
- [ ] Разобраться с игнорируемыми textureView в Floor и depthTest в debug-вызовах.
- [ ] Вынести FVkShadowCascades в общую shadow math.
- [ ] При необходимости заменить длинный конструктор backend на конфигурацию с именованными полями.
- [ ] Убрать устаревшие комментарии, пустой PrivateVulkanImpl.cpp, опечатки и лишние includes отдельной механической правкой.

## Проверка и порядок
Начать с пункта 1 и владения ресурсами, затем scheduler/resize, хранилища и проходы.
После каждой реализации: собрать VulkanBackend и Sandbox; проверить startup/shutdown,
resize/minimize/restore, обновление света и удаление ресурсов с validation.
CPU-тесты: сортировка, диапазоны памяти, слоты и переходы состояния кадра.
Полный render graph отложен до появления потребности в динамических цепочках проходов.

## Журнал решений
- 2026-09-05: список сохранён; начато обсуждение пункта 1.
- 2026-09-05: согласован [[nodiscard]] bool по всей цепочке и условный Submit/EndFrame в Application. Изменены оба бэкенда; остальные подпункты не считаются завершёнными.
- Проверка изменения: Debug-сборка Sandbox вместе с VulkanBackend, OpenGLBackend, Lux и FleurEngine завершилась успешно (с предупреждениями компилятора); git diff --check прошёл. Runtime-проверки resize/validation не выполнялись. Для MSBuild понадобилось нормализовать регистр переменных окружения дочернего процесса из-за конфликта Path/PATH.
