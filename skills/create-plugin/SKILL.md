---
name: create-plugin
description: Use when creating, renaming, moving, refactoring, or reviewing an official plugin package, including plugin family, namespace, target, component, module prefix, contract id, and structure rules.
---

# Skill: Create Plugin

**Extends:** `create-library`. Плагин — это **C++ библиотека** с дополнительными
структурными правилами. Сначала применяй ВСЕ правила `create-library` (структура файлов,
расширения `.cppm/.hpp/.hxx/.cpp`, `details/`, парный инвариант, `_impl`, R1–R7). Этот
скилл уточняет организацию семейств, namespace/target/contract-маппинг, публичные
module-слайсы и владение реализацией плагина.

**Когда применять:** создание/переименование/перемещение плагина; ревью того, в том ли
семействе плагин и верен ли его namespace/target.

## 1. Расположение и namespace
- `<family>` — доменный путь, а не обязательно один сегмент. Разрешённые вложенные
  семейства задаёт repo-root `AGENTS.md`: сейчас `net/http` и `net/p2p`.
  Например, leaf `plugins/net/http/server` владеет namespace
  `forge::plugins::net::http::server`; дополнительные уровни ради реализации
  или отдельной программы не добавляются.
- Плагин живёт под `plugins/<family>/<name>/` (а не `libraries/<lib>/`).
- Владеет **листовым** namespace `<ns>::plugins::<family>::<name>`.
- Структура файлов внутри — по `create-library` (`include/<ns>/plugins/<family>/<name>/*.cppm`,
  `details/*.hxx`, корневые `*.cpp`).

## 2. Детерминированный маппинг (5 форм из одного листа)
Всё выводится из `<ns>::plugins::<family>::<name>` по `:: ↔ _ ↔ .`:

| Форма | Значение |
|---|---|
| namespace | `<ns>::plugins::<family>::<name>` |
| CMake target | `<ns>_plugins_<family>_<name>` |
| package component | `plugins_<family>_<name>` |
| module-префикс | `<ns>.plugins.<family>.<name>` |
| contract id | `"<ns>.plugins.<family>.<name>"` |
| доп. contract id | суффикс: `"<ns>.plugins.<family>.<name>.<slice>"` |
| каталог / include | `plugins/<family>/<name>/` · `include/<ns>/plugins/<family>/<name>/` |

Все 5 форм обязаны соответствовать листу — рассинхрон любой из них = баг.
Для вложенного семейства каждый сегмент участвует в маппинге:
`net/http/server` → `net::http::server` → `net_http_server` →
`net.http.server`. Пример target: `forge_plugins_net_http_server`;
config section: `plugins.net.http.server`. Все промежуточные уровни пусты,
конфигурация и lifecycle принадлежат конечному плагину.

## 3. Правила семейства

**P1. Член = функциональная роль.** `<name>` называет, **что плагин делает/чем владеет**
(роль-существительное): `server`, `node`, `signer`, `keyvalue`. **Не** сторона контракта
(`provider`/`consumer`), **не** активность, **не** бэкенд-как-семейство.

**P2. Семейство = домен, зеркалит домен-либу.** `<family>` — домен, который плагин
обслуживает, зеркаля либу `<ns>::<family>`. **Бэкенд-как-член разрешён** (`store::sqlite`,
`db::rocksdb` — домен + бэкенд).

**P3. Группируем по тому, ЧЕМ артефакт является.** Плагин группируется по своему домену
(`plugins::<domain>::<role>`). Приложение группируется по app-hood, и т.д. — head noun
задаёт дерево.

**P4. API-family naming задаёт `AGENTS.md`.** Этот skill не переопределяет дерево
`forge::api` и не выводит порядок `api`/channel самостоятельно. При выборе namespace
API binding сначала применяй актуальное правило API family из repo-root `AGENTS.md`.

**P5. Промежуточные уровни пусты.** Каждый промежуточный namespace в
`<ns>::plugins::<family>` — пустая группировка; типы только в конечном листе
`<ns>::plugins::<family>::<name>`. Вложенность не создаёт aggregate plugin,
module или target и не объединяет независимые lifecycle.

**P6. Размещение по слою (produces/consumes).** Плагин живёт в домене, который **обслуживает**:
производит/держит состояние домена X → `X`; потребляет нижний слой, чтобы обслужить домен Y
→ `Y` (вход, не выход). Зависимости односторонние, без циклов/инверсий.

## 4. Публичные module-слайсы
Под `include/<ns>/plugins/<family>/<name>/` (по R1 из create-library):
- `plugin.cppm` — класс плагина и единственная статическая фабрика
  `plugin::descriptor(...)`; отдельный `descriptor.cppm` не создавать
- `api.cppm` — типизированные локальные контракты
- `types.cppm` — config + DTO-типы
- `exceptions.cppm` — типизированные исключения
- опц. доп. публичный слайс (напр. `middleware.cppm`) — под тем же листовым namespace
- **Без** aggregate-only `.cppm`.

Имена и пары приватных файлов определяют R5 и R7 из
[create-library](../create-library/SKILL.md).

### Каноническая реализация plugin/API

- `plugin.cppm` + `plugin.cpp` объявляют и реализуют public plugin lifecycle и
  канонический, в том числе конфигурируемый, `descriptor(...)`.
- Фабрика объявляется как
  `[[nodiscard]] static forge::app::plugin_descriptor descriptor();`
  внутри `plugin` в `plugin.cppm`, а определяется out-of-line в `plugin.cpp`.
  Если нужна программная конфигурация, эта же фабрика принимает
  `plugin_options options = {}`; отдельная default-фабрика не нужна.
  Потребитель импортирует `...plugin` и вызывает `plugin::descriptor(...)`.
  Свободная `descriptor(...)`, `default_descriptor()`, descriptor-only
  `descriptor.cppm/.cpp`, aliases и forwarding wrappers запрещены.
  При переносе сохраняются параметры, plugin id, dependencies,
  `enabled_by_default` и поведение factory.
- `details/plugin_impl.hxx` + `plugin_impl.cpp` содержат `plugin::impl`, его методы
  и принадлежащие ему вложенные типы. Concrete API implementation и lifecycle
  facade в этих файлах запрещены.
- Реализацию API объявляй самостоятельным классом в namespace плагина. Имя класса —
  имя интерфейса с суффиксом `_impl`. Для интерфейса `api` это класс `api_impl`
  в `details/api_impl.hxx` и `api_impl.cpp`. Для `configuration_api` — класс
  `configuration_api_impl` в `details/configuration_api_impl.hxx` и `configuration_api_impl.cpp`.
  Если классу нужен доступ к закрытому имени `plugin::impl`, объяви его другом
  в `plugin`, например `friend class api_impl;`.
- При приведении существующего вложенного обработчика (например, `plugin::api_impl`)
  к этому правилу вынеси его в namespace плагина и обнови определения методов.
  Секции большого `plugin_impl.cpp` с методами самого `plugin::impl` сохраняют
  основу имени владельца, например `plugin_impl_cleanup.cpp` (R5).
- Конкретная реализация API получает через конструктор тот же экземпляр
  `plugin::impl`, которым пользуется плагин. Поле `_plugin` ссылается на этот
  экземпляр. Выбирай вид ссылки так, чтобы `plugin::impl` жил весь вызов,
  включая отложенное исполнение корутин. Если `plugin::impl` владеет
  обработчиком, используй обратную ссылку без цикла владения.
- Метод реализации API проверяет запрос, принимает решение по его контракту
  и формирует ответ. Общие операции реализуй в `plugin::impl` и вызывай
  напрямую через `_plugin`, без промежуточных фасадов.
- Pure-virtual `api.cppm` не получает декоративный `api.cpp`. `api.cpp` допустим только
  для out-of-line реализации concrete public entities, объявленных в `api.cppm`.
- Общие public entrypoints `configure`, `provide`, `initialize`,
  `after_initialize`, `startup`, `request_stop` и `shutdown` принадлежат
  `forge::app::plugin` и не переопределяются. Конкретный плагин реализует
  соответствующие protected `on_*` hooks прямо в `plugin.cpp`.
  Общий lifecycle handle композиционно передаётся private resource owners;
  параллельные phase enums для того же plugin lifecycle запрещены.
  Backend-specific resource states не заменяются общим состоянием плагина.
  Одноразовые lifecycle helper
  facade и пустые helper headers для них запрещены.
- Небольшие приватные записи, перечисления и вспомогательные типы, которыми
  владеет `plugin::impl` или конкретная реализация API, объявляй внутри этого
  класса в его `details/*_impl.hxx`. Они входят в парные файлы владельца.
  Самостоятельный приватный компонент объявляй в `details/<exact_entity>.hxx`,
  его нетривиальные методы реализуй в парном `<exact_entity>.cpp`.
- Реализуй внутренние операции плагина методами класса, которому они
  принадлежат. Для операции без объекта используй `static`-метод владельца.
  Свободные функции реализации запрещены, в том числе в анонимном namespace.

## 5. Методы проверки (перед добавлением/переименованием)

**V1. В том ли семействе?** is-a мастер-тест: «`<name>` — это **вид** `<family>` (kind/view)?»
Да → семейство верное. Нет → проверить роль, обслуживаемый домен и актуальные naming
rules из `AGENTS.md`, не изобретая локальное правило порядка namespace segments.

**V2. Семейство оправдано?** ≥2 is-a членов, ИЛИ uniform-nest политика проекта + правдоподобный
будущий сиблинг. Singleton-семейство по активности/бэкенду без сиблингов → пересмотреть.

**V3. Член по роли?** Не `provider`/`consumer`, не активность, не бэкенд-как-семейство (P1).

**V4. Маппинг консистентен?** Все 5 форм (§2) выводятся из листа по `:: ↔ _ ↔ .` — сверить
namespace/target/component/module/contract.

**V5. Группировка пуста?** В `<ns>::plugins::<family>` нет объявлений типов (P5).

**V6. Слой верный?** produces/consumes (P6); нет восходящих/циклических зависимостей.

## 6. Линт-гейты (grep)
```sh
P=plugins/<family>/<name>; NS=<ns>
# типы только в листе, группировочный уровень пуст (V5)
grep -rE '^(export )?(struct|class|enum)' "include/$NS/plugins/<family>/" \
  | grep -v "/plugins/<family>/<name>/"            # → пусто
# нет aggregate-only модулей
# 5 форм согласованы (V4): сверить target/component/module/contract против namespace листа
# слой (P6): нижний слой не импортит домен этого плагина (направление задаётся проектом)
```

## 7. Файлы реализации
Структура файлов, расширения, `details/`, парный инвариант, `_impl` и разбиение `.cpp`
заданы в `create-library`. Вложенные приватные типы из раздела 4 входят в
компонент-владелец и используют его пару файлов.

---

## Интеграция в AGENTS.md (ссылка, без дублирования правил)
```md
## Plugins
Структура и нейминг плагинов заданы скиллом `create-plugin` (который расширяет
`create-library`). Перед созданием, переименованием ИЛИ правкой плагина — загрузи
и применяй `create-plugin`. Не авторь структуру/namespace/target плагина по памяти.
Правила здесь не дублируются.
```
