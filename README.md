# C++17: динамическая память, объекты и аллокаторы

Визуальный конспект двух семинаров. На слайдах: заголовок — вопрос или результат; схема/код — объяснение; нижняя строка — вывод; отдельная полоса «Далее» связывает текущий результат со следующим слайдом. Синяя метка указывает исходник, бирюзовая — запуск. Песочный цвет означает выделенное хранилище, бирюзовый — живой объект, серый — свободную область, красный — ошибку или недоступное место.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Каждая программа в `examples/` — отдельный самодостаточный `.cpp`: все классы и вспомогательные функции определены в нём. Общие определения намеренно повторяются, чтобы на семинаре достаточно было открыть один файл.

[Подробный конспект для самостоятельного изучения](README_DEEP.md). Числовые примеры — Linux x86-64, GCC 14.2/libstdc++; условные схемы не задают внутреннюю реализацию STL.

# Семинар 1. От одного объекта к аллокатору контейнера

## Один объект: создание и уничтожение

![Класс Ticket](illustrations/object_ticket.png)

**Код:** [01_basic_new_delete.cpp](examples/01_basic_new_delete.cpp)

![Создание и удаление билета](illustrations/basic_cycle.png)

**Запуск:** [01_basic_new_delete.cpp](examples/01_basic_new_delete.cpp) — `./build/01_basic_new_delete`.

Конструктор и деструктор видны в консоли. Разберём, что происходит до первого и после второго вызова.

## Что происходит внутри new и delete

![Две стадии new-выражения](illustrations/04_new.png)

![Две стадии delete-выражения](illustrations/05_delete.png)

Чтобы увидеть скрытые вызовы, добавим в класс две функции работы с памятью. Откроем демонстрацию и объявление класса до обсуждения сигнатур.

**Код:** [02_trace_new_delete.cpp](examples/02_trace_new_delete.cpp)

![Какие функции добавляем в Ticket](illustrations/trace_declarations.png)

![Сигнатура функции выделения](illustrations/new_signature.png)

![Сигнатура функции освобождения](illustrations/delete_signature.png)

![Классовые функции статические](illustrations/static_members.png)

![Глобальный поиск функций](illustrations/global_scope.png)

![Логирование выделения и освобождения](illustrations/06_new_trace.png)

**Код:** [02_trace_new_delete.cpp](examples/02_trace_new_delete.cpp)

![Четыре наблюдаемых действия](illustrations/06a_ticket.png)

**Запуск:** [02_trace_new_delete.cpp](examples/02_trace_new_delete.cpp) — `./build/02_trace_new_delete`.

![Что изменилось по сравнению с обычным Ticket](illustrations/overload_contract.png)

Теперь можем проверить, какой именно вариант функции выбирается языком.

![Явный выбор глобальной пары](illustrations/global_lookup.png)

**Запуск:** [02b_global_lookup.cpp](examples/02b_global_lookup.cpp) — `./build/02b_global_lookup`.

Разобрали успешный путь. Что произойдёт, если объект не удастся создать после получения блока?

![Ошибка в конструкторе](illustrations/07_throw.png)

**Запуск:** [02a_constructor_failure.cpp](examples/02a_constructor_failure.cpp) — `./build/02a_constructor_failure`.

Функции выделения и освобождения не создают объектов. Вызовем их непосредственно.

## Получаем память отдельно от объекта

![Выделение и освобождение без конструктора](illustrations/raw_functions.png)

**Запуск:** [03_raw_storage.cpp](examples/03_raw_storage.cpp) — `./build/03_raw_storage`.

Глобальная функция выделяет подходящий блок. Но если место уже есть, например внутри нашего массива байтов, как убедиться, что его можно использовать для Ticket?

## Placement new: создание объекта в готовой памяти

![Размер и выравнивание на примере адресов](illustrations/08_alignment.png)

![Зачем нужен std::byte](illustrations/byte_storage.png)

![Требования к хранилищу](illustrations/storage_requirements.png)

![Что будет, если хранилище не подходит](illustrations/storage_check.png)

**Запуск:** [04b_aligned_storage.cpp](examples/04b_aligned_storage.cpp) — `./build/04b_aligned_storage`.

![Конструируем билет по заданному адресу](illustrations/09_placement.png)

**Код:** [04_placement.cpp](examples/04_placement.cpp)

**Запуск:** [04_placement.cpp](examples/04_placement.cpp) — `./build/04_placement`.

![Явный деструктор и повторное использование](illustrations/10_reuse.png)

**Запуск:** [04a_reuse_storage.cpp](examples/04a_reuse_storage.cpp) — `./build/04a_reuse_storage`.

При успешном создании мы сами уничтожили объект. Теперь рассмотрим неудачную инициализацию в готовом хранилище.

## Placement delete: что делать, если конструктор бросил исключение

![Стандартная пара функций размещения](illustrations/placement_pair.png)

![Зачем нужен учёт занятости и восстановление флага](illustrations/slot_problem.png)

**Код:** [05_placement_delete.cpp](examples/05_placement_delete.cpp) — весь эксперимент в одном файле.

![Определение Slot](illustrations/slot_type.png)

![Почему Ticket(-1) не создаётся](illustrations/slot_constructor.png)

![Получение адреса и снятие отметки о занятости](illustrations/placement_functions.png)

![Проверяем повторное использование после исключения](illustrations/placement_rollback.png)

**Запуск:** [05_placement_delete.cpp](examples/05_placement_delete.cpp) — `./build/05_placement_delete`.

![Успешное создание и ручное освобождение места](illustrations/placement_success.png)

**Запуск:** [05a_placement_success.cpp](examples/05a_placement_success.cpp) — `./build/05a_placement_success`.

Теперь можно собрать обычный new/delete из отдельных операций и явно обработать обе ветви.

## Соединяем четыре отдельные операции

![Получаем байты и создаём Ticket](illustrations/10a_raw_new.png)

![Уничтожаем и возвращаем блок](illustrations/10b_raw_delete.png)

**Запуск:** [06_manual_lifetime.cpp](examples/06_manual_lifetime.cpp) — `./build/06_manual_lifetime`.

![Возврат блока при исключении](illustrations/manual_failure.png)

**Запуск:** [06a_manual_failure.cpp](examples/06a_manual_failure.cpp) — `./build/06a_manual_failure`.

## Итоги: что делает язык и что делает программист

![Обычные new и delete: полный цикл](illustrations/summary_new_delete.png)

![Обычный new: две причины исключения](illustrations/summary_new_failure.png)

![Требования к собственным функциям выделения и освобождения](illustrations/summary_custom_pair.png)

![Готовая память: обычная и пользовательская placement new/delete](illustrations/summary_placement_pair.png)

Мы разобрались, кто и когда вызывает функции работы с памятью. Осталось понять, откуда глобальная функция получает блок.

## Откуда берётся память: необходимый минимум об ОС

![Адресное пространство процесса](illustrations/04b_process.png)

![Уровни получения памяти](illustrations/04a_layers.png)

![Зачем менеджеру крупные области](illustrations/04c_manager.png)

![Запрос из существующей области](illustrations/04d_allocate.png)

![Получение новой области](illustrations/04e_os_request.png)

![Возврат и повторное использование блока](illustrations/04f_release.png)

Вызовем функции библиотечного менеджера непосредственно, без объектов C++.

![Наблюдаем получение и освобождение блоков](illustrations/04g_malloc.png)

**Запуск:** [07_malloc_free.cpp](examples/07_malloc_free.cpp) — `./build/07_malloc_free`.

Когда объектов много, эти же четыре действия можно поручить готовому контейнеру.

## От одного объекта к контейнеру

![Объект vector и хранилище его элементов](illustrations/container_goal.png)

Что произойдёт, когда число элементов достигнет capacity?

![Почему при росте нужна новая память](illustrations/00_push_growth.png)

![Зачем существует reserve](illustrations/00_reserve_reason.png)

**Запуск:** [08_vector_growth.cpp](examples/08_vector_growth.cpp) — `./build/08_vector_growth`.

Проверим на классе Ticket: выделяется ли память отдельно от создания элементов?

![Вектор получает память, но не создаёт лишние Ticket](illustrations/03_ticket_experiment.png)

**Запуск:** [09_vector_lifetime.cpp](examples/09_vector_lifetime.cpp) — `./build/09_vector_lifetime`.

Теперь понятны четыре действия контейнера. Выделим операции с хранилищем в отдельный интерфейс.

## Кто выделяет память контейнеру

![Из исходной ёмкости 3 в ёмкость 8](illustrations/00_reserve_transfer.png)

**Запуск:** [10a_reserve_address.cpp](examples/10a_reserve_address.cpp) — `./build/10a_reserve_address`.

![Обязанности контейнера и аллокатора](illustrations/00_contract.png)

Если контейнеру нужен только подходящий блок, источник памяти можно выбирать независимо.

![Зачем выбирать другой источник памяти](illustrations/00_policy.png)

Посмотрим, как выбор источника выражен в шаблоне vector.

![Второй шаблонный параметр vector](illustrations/00_default_example.png)

![Как узнать выбранный тип](illustrations/00_allocator_alias.png)

![Как получить аллокатор конкретного вектора](illustrations/00_allocator_object.png)

**Запуск:** [10_allocator_parameter.cpp](examples/10_allocator_parameter.cpp) — `./build/10_allocator_parameter`.

![Примеры параметров других контейнеров](illustrations/other_containers.png)

**Запуск:** [10b_other_containers.cpp](examples/10b_other_containers.cpp) — `./build/10b_other_containers`.

Разберём механизм, который выбирается по умолчанию.

## Как устроен std::allocator в C++17

![От интерфейса к реализации](illustrations/14b_std_impl.png)

![Перевод элементов в байты](illustrations/14c_std_allocate.png)

![Возврат блока стандартному источнику](illustrations/14d_std_release.png)

Проверим, вызывает ли стандартный allocate конструкторы.

![Определение Probe](illustrations/probe_type.png)

**Код:** [11_std_allocator.cpp](examples/11_std_allocator.cpp)

![Проверяем std::allocator без vector](illustrations/14e_std_demo.png)

**Запуск:** [11_std_allocator.cpp](examples/11_std_allocator.cpp) — `./build/11_std_allocator`.

![Выравнивание стандартного аллокатора](illustrations/allocator_alignment.png)

**Запуск:** [11a_allocator_alignment.cpp](examples/11a_allocator_alignment.cpp) — `./build/11a_allocator_alignment`.

![Совместимость экземпляров стандартного аллокатора](illustrations/allocator_equality.png)

**Запуск:** [11b_allocator_equality.cpp](examples/11b_allocator_equality.cpp) — `./build/11b_allocator_equality`.

Мы уже знаем, как работает `std::allocator`. Чтобы заменить его другим классом, сначала определим, какие операции и гарантии необходимы контейнеру.

## Контракт аллокатора: что обязан реализовать свой класс

![Обязательный интерфейс](illustrations/contract_signatures.png)

**Код:** [12_allocator_traits.cpp — MinimalAllocator](examples/12_allocator_traits.cpp).

![Правила работы с блоком](illustrations/contract_resource.png)

### Копии аллокатора и совместимость

![Зачем контейнеру копия аллокатора](illustrations/contract_copy.png)

**Код:** [11c_allocator_copy.cpp](examples/11c_allocator_copy.cpp).

![Что означает равенство экземпляров](illustrations/contract_equal.png)

**Запуск:** [11c_allocator_copy.cpp](examples/11c_allocator_copy.cpp) — `./build/11c_allocator_copy`.

### Зачем контейнеру аллокатор другого типа

![Устройство vector и list](illustrations/contract_node.png)

![Rebind: тип аллокатора для узла](illustrations/contract_rebind.png)

![Шаблонный конструктор и обычное копирование](illustrations/contract_convert.png)

![Реализация сравнения](illustrations/contract_compare_code.png)

**Код:** [11d_allocator_rebind.cpp](examples/11d_allocator_rebind.cpp) — класс `MinimalAllocator` и первая часть `main` (ручное преобразование).

![Проверяем преобразование внутри std::list](illustrations/contract_list_demo.png)

**Запуск:** [11d_allocator_rebind.cpp](examples/11d_allocator_rebind.cpp) — `./build/11d_allocator_rebind`.

Свой класс не обязан повторять все члены `std::allocator`. Но контейнеру всё равно необходимо создавать и уничтожать элементы. Как вызвать эти операции, если у выбранного класса нет таких методов?

## Зачем нужен allocator_traits

![Учебный Item](illustrations/item_type.png)

![Проблема прямых вызовов](illustrations/traits_problem.png)

![Единый интерфейс и выбор реализации](illustrations/14_allocator_role.png)

![Типы и операции по умолчанию](illustrations/traits_defaults.png)

**Код:** [12_allocator_traits.cpp](examples/12_allocator_traits.cpp) — `MinimalAllocator`, затем `experiment(A& alloc)` и `main`.

![Одинаковый алгоритм для двух типов](illustrations/15_traits.png)

![Сравниваем вывод](illustrations/15a_traits_destroy.png)

**Запуск:** [12_allocator_traits.cpp](examples/12_allocator_traits.cpp) — `./build/12_allocator_traits`.

Один алгоритм компилируется и работает с обоими типами. У `MinimalAllocator` нет `construct` и `destroy`: их стандартное поведение предоставил `allocator_traits`. Само выделение и возврат памяти остались обязанностью аллокатора. Добавим к этому минимальному интерфейсу логирование, чтобы увидеть запросы реального вектора.

## Первый собственный аллокатор: LoggingAllocator

![Пишем allocate](illustrations/16_logging.png)

**Код:** [13_logging_vector.cpp](examples/13_logging_vector.cpp)

![Пишем deallocate](illustrations/16a_logging_free.png)

**Код:** [13_logging_vector.cpp](examples/13_logging_vector.cpp)

![Дополняем контракт](illustrations/16b_logging_contract.png)

**Код:** [13_logging_vector.cpp](examples/13_logging_vector.cpp)

![Подключаем LoggingAllocator к vector](illustrations/17_vector_demo.png)

![Рост и clear](illustrations/17b_vector_destroy.png)

**Запуск:** [13_logging_vector.cpp](examples/13_logging_vector.cpp) — `./build/13_logging_vector`.

Операции с памятью теперь наблюдаемы. На следующем семинаре меняем саму стратегию выделения памяти.

# Семинар 2. Комплексная задача и собственный аллокатор

## Комплексная задача: результаты поиска интернет-магазина

![Входные товары и готовые группы](illustrations/01d_batch_context.png)

![Тип Record и входные данные](illustrations/01j_input.png)

**Код:** [14_search_baseline.cpp](examples/14_search_baseline.cpp)

![Подсчёт числа товаров в категориях](illustrations/01l_reserve.png)

**Код:** [14_search_baseline.cpp](examples/14_search_baseline.cpp)

![Распределение записей](illustrations/01n_manual_filter.png)

**Код:** [14_search_baseline.cpp](examples/14_search_baseline.cpp)

![Сортируем группы](illustrations/01r_sort.png)

**Код:** [14_search_baseline.cpp](examples/14_search_baseline.cpp)

**Запуск:** [14_search_baseline.cpp](examples/14_search_baseline.cpp) — `./build/14_search_baseline`.

Функционально задача решена. При большом числе запросов сравним стратегии хранения промежуточных списков.

## Проблема: много короткоживущих списков

![Распределение меняется между запросами](illustrations/01y_sizes.png)

![Вариант A: создаём списки заново](illustrations/search_fresh.png)

![Вариант B: сохраняем векторы](illustrations/01i_alternatives.png)

**Запуск:** [15_search_reuse.cpp](examples/15_search_reuse.cpp) — `./build/15_search_reuse`.

Сохранять отдельные максимальные ёмкости необязательно, если все временные списки заканчивают жизнь вместе.

![Вариант C: общая рабочая память](illustrations/01c_reuse.png)

Реализуем выделение непересекающихся блоков общего буфера.

## Шаг 1. Реализуем общий источник памяти — LinearArena

![Принцип линейного выделения](illustrations/20_bump.png)

![Пропускаем байты для выравнивания](illustrations/21_padding.png)

![Поля LinearArena](illustrations/22_arena_state.png)

**Код:** [16_linear_arena.cpp](examples/16_linear_arena.cpp)

![Ищем подходящий адрес через std::align](illustrations/23_arena_allocate.png)

**Код:** [16_linear_arena.cpp](examples/16_linear_arena.cpp)

![Фиксируем выделение только после успеха](illustrations/23a_arena_commit.png)

**Код:** [16_linear_arena.cpp](examples/16_linear_arena.cpp)

![Проверяем выделение и исчерпание памяти](illustrations/24_arena_demo.png)

**Запуск:** [16_linear_arena.cpp](examples/16_linear_arena.cpp) — `./build/16_linear_arena`.

Ресурс умеет выделять участки массива байтов. Контейнер запрашивает элементы — нужен адаптер.

## Шаг 2. LinearAllocator<T>: интерфейс для контейнера

![Перевод элементов в байты](illustrations/25_adapter.png)

![Несколько аллокаторов — одна арена](illustrations/27_allocator_contract.png)

**Код:** [17_linear_vector.cpp](examples/17_linear_vector.cpp)

![Проверки перед запросом](illustrations/26_allocator.png)

**Код:** [17_linear_vector.cpp](examples/17_linear_vector.cpp)

![Получаем указатель на существующий объект](illustrations/launder_pointer.png)

**Запуск:** [17a_launder.cpp](examples/17a_launder.cpp) — `./build/17a_launder`.

![Получаем типизированное хранилище](illustrations/26a_allocator_storage.png)

**Код:** [17_linear_vector.cpp](examples/17_linear_vector.cpp)

![Совместимость аллокаторов](illustrations/27a_allocator_equal.png)

**Код:** [17_linear_vector.cpp](examples/17_linear_vector.cpp)

![Возвращаем память целиком](illustrations/28_deallocate.png)

**Код:** [17_linear_vector.cpp](examples/17_linear_vector.cpp)

Интерфейс готов. Проверим поведение при реальном использовании vector.

## Шаг 3. Проверяем LinearAllocator в std::vector

![Подключаем собственный класс](illustrations/29_vector.png)

![Что происходит при перераспределении](illustrations/30_growth_cost.png)

**Запуск:** [17_linear_vector.cpp](examples/17_linear_vector.cpp) — `./build/17_linear_vector`.

![Два vector в одной arena](illustrations/29a_shared.png)

**Запуск:** [18_shared_arena.cpp](examples/18_shared_arena.cpp) — `./build/18_shared_arena`.

![Проверяем граничные случаи](illustrations/30a_checks.png)

**Запуск:** [19_allocator_checks.cpp](examples/19_allocator_checks.cpp) — `./build/19_allocator_checks`.

После проверок возвращаемся к исходной прикладной задаче.

## Шаг 4. Решаем исходную задачу с общим буфером

![Три группы с одним ресурсом](illustrations/32_batch_filter.png)

![Уничтожение ответа и сброс](illustrations/34_batch_reset.png)

**Запуск:** [20_search_arena.cpp](examples/20_search_arena.cpp) — `./build/20_search_arena`.

Одинаковый ответ получен. Сравним расход памяти и число запросов.

## Шаг 5. Сравниваем три стратегии

![Сравнение памяти](illustrations/37b_frame_comparison.png)

**Запуск:** [21_search_compare.cpp](examples/21_search_compare.cpp) — `./build/21_search_compare`.

![Границы применимости](illustrations/35_limits.png)

# Дополнительный материал

## Дополнение C++17: готовое решение в STL

![Готовый монотонный ресурс](illustrations/36_pmr.png)

**Запуск:** [22_pmr.cpp](examples/22_pmr.cpp) — `./build/22_pmr`.

## Дополнение C++20: создание объекта в готовой памяти

![Библиотечная обёртка construct_at](illustrations/cpp20_construct.png)

**Запуск:** [23_cpp20.cpp](examples/23_cpp20.cpp)

```bash
cmake -S . -B build -DALLOCATORS_CPP20=ON
cmake --build build --target 23_cpp20
./build/23_cpp20
```
