# -*- coding: utf-8 -*-
"""Generate settings_ui_help.inc.h with SettingHelp + GroupHelp."""
from pathlib import Path

# key -> (en, uk, ru)
HELP = {
    "Appearance.Position": (
        "Where the island sits on the screen.",
        "Де на екрані розташовується острів.",
        "Где на экране располагается остров.",
    ),
    "Appearance.SizeScale": (
        "Overall scale of the island relative to the default size.",
        "Загальний масштаб острова відносно стандартного розміру.",
        "Общий масштаб острова относительно стандартного размера.",
    ),
    "Appearance.AutoDpiScale": (
        "Scale the island with the monitor DPI automatically.",
        "Автоматично масштабувати острів за DPI монітора.",
        "Автоматически масштабировать остров по DPI монитора.",
    ),
    "Appearance.OffsetX": (
        "Horizontal nudge from the chosen position.",
        "Горизонтальний зсув від обраної позиції.",
        "Горизонтальный сдвиг от выбранной позиции.",
    ),
    "Appearance.OffsetY": (
        "Vertical nudge from the chosen position.",
        "Вертикальний зсув від обраної позиції.",
        "Вертикальный сдвиг от выбранной позиции.",
    ),
    "Appearance.SeparateExpandedOffsetY": (
        "Use a different vertical offset when the island is expanded.",
        "Окремий вертикальний зсув для розгорнутого острова.",
        "Отдельный вертикальный сдвиг для раскрытого острова.",
    ),
    "Appearance.OffsetYExpanded": (
        "Vertical offset used only in the expanded state.",
        "Вертикальний зсув лише для розгорнутого стану.",
        "Вертикальный сдвиг только для раскрытого состояния.",
    ),
    "Appearance.TargetMonitor": (
        "Which display shows the island.",
        "На якому моніторі показувати острів.",
        "На каком мониторе показывать остров.",
    ),
    "Appearance.ProgressStyle": (
        "How download and task progress is drawn on the island.",
        "Як малюється прогрес завантажень і задач на острові.",
        "Как рисуется прогресс загрузок и задач на острове.",
    ),
    "Appearance.BackdropMaterial": (
        "Override theme backdrop (auto uses Themes backdrop).",
        "Перевизначити підложку теми (auto бере з Теми).",
        "Переопределить подложку темы (auto берёт из Темы).",
    ),
    "Appearance.UseDirectComposition": (
        "Use DirectComposition for smoother composition when available.",
        "Використовувати DirectComposition для плавнішої композиції.",
        "Использовать DirectComposition для более плавной композиции.",
    ),
    "Appearance.ShapeStyle": (
        "Outer shape of the island (pill, Windows 11 flyout, or notch).",
        "Зовнішня форма острова (пігулка, Windows 11 або виріз).",
        "Внешняя форма острова (таблетка, Windows 11 или вырез).",
    ),
    "Appearance.BorderMergedMode": (
        "Blend the island edge with the screen bezel when docked.",
        "Злити край острова з рамкою екрана біля краю.",
        "Слить край острова с рамкой экрана у края.",
    ),
    "Behavior.AlwaysOnTop": (
        "Keep the island above other windows.",
        "Тримати острів поверх інших вікон.",
        "Держать остров поверх других окон.",
    ),
    "Behavior.AutoHideIdleSeconds": (
        "Left hides immediately. Choose 1–60 seconds of inactivity or move all the way right to keep the island visible. Karaoke lyrics keep the island on screen while a track is playing. After hiding, a marker stays where the island was.",
        "Ліворуч — ховати одразу, праворуч — показувати завжди. Між ними — від 1 до 60 секунд бездіяльності. Караоке тримає острів на екрані, поки грає трек. Після ховання на місці острова лишається позначка.",
        "Слева — скрывать сразу, справа — показывать всегда. Между ними — от 1 до 60 секунд бездействия. Караоке держит остров на экране, пока играет трек. После скрытия на месте острова остаётся метка.",
    ),
    "Behavior.AutoHideStyle": (
        "What stays after auto-hide: a thin strip, or a seasonal marker for the current date. Winter is a fir branch with snow and a hanging bauble or snowflake that sways. Click the branch or the charm to bring the island back.",
        "Що лишається після автоприховування: тонка смужка або святкова позначка за датою. Взимку — гілка ялинки зі снігом і іграшкою чи сніжинкою, що хитається. Клік по гілці або іграшці повертає острів.",
        "Что остаётся после автоскрытия: тонкая полоска или праздничная метка по дате. Зимой — ветка ёлки со снегом и игрушкой или снежинкой, которая качается. Клик по ветке или игрушке возвращает остров.",
    ),
    "Behavior.ExpandMode": (
        "How a visible island expands media or the dashboard: hover, click, or both.",
        "Як видимий острів розкриває медіа чи дашборд: наведенням, кліком чи обома.",
        "Как видимый остров раскрывает медиа или дашборд: наведением, кликом или обоими.",
    ),
    "Behavior.UnhideOnHover": (
        "After auto-hide, bring the island back when the pointer moves over the leftover marker (the thin strip or the seasonal branch and charm). Not the same as Expand mode.",
        "Після автоприховування показати острів, коли курсор над залишковою позначкою (смужка або святкова гілка з іграшкою). Це не те саме, що Розкриття.",
        "После автоскрытия показать остров, когда курсор над оставшейся меткой (полоска или праздничная ветка с игрушкой). Это не то же, что Раскрытие.",
    ),
    "Behavior.AllowDragMove": (
        "Drag the island with the mouse to reposition it.",
        "Перетягувати острів мишкою, щоб змінити позицію.",
        "Перетаскивать остров мышью, чтобы сменить позицию.",
    ),
    "Behavior.AutoHideFullscreen": (
        "Hide the island while a fullscreen app is in the foreground.",
        "Ховати острів, коли на передньому плані повноекранний додаток.",
        "Скрывать остров, когда на переднем плане полноэкранное приложение.",
    ),
    "Behavior.WheelStep": (
        "Volume change per mouse-wheel notch over the island.",
        "Крок гучності на один оберт коліщатка над островом.",
        "Шаг громкости на один щелчок колеса над островом.",
    ),
    "Behavior.AppBlacklist": (
        "Comma-separated exe names that suppress the island.",
        "Список exe через кому, для яких острів ховається.",
        "Список exe через запятую, для которых остров скрывается.",
    ),
    "Behavior.BlacklistMode": (
        "Match blacklist against the foreground window or any running process.",
        "Порівнювати чорний список з активним вікном чи будь-яким процесом.",
        "Сверять чёрный список с активным окном или любым процессом.",
    ),
    "Behavior.ClickThroughModifier": (
        "Hold this modifier to click through the island to windows below.",
        "Утримуйте цей модифікатор, щоб клікати крізь острів на вікна під ним.",
        "Удерживайте этот модификатор, чтобы кликать сквозь остров на окна под ним.",
    ),
    "Animations.ExpandedMediaTransitions": (
        "Animate transitions inside the expanded media view.",
        "Анімувати переходи в розгорнутому медіавигляді.",
        "Анимировать переходы в раскрытом медиавиде.",
    ),
    "Animations.TargetFPS": (
        "Preferred animation frame rate (auto follows the display).",
        "Бажана частота кадрів анімації (auto — як у дисплея).",
        "Желаемая частота кадров анимации (auto — как у дисплея).",
    ),
    "Animations.AnimationStyle": (
        "Motion character: smooth, default, bouncy, or snappy.",
        "Характер руху: smooth, default, bouncy або snappy.",
        "Характер движения: smooth, default, bouncy или snappy.",
    ),
    "Animations.AnimationSpeed": (
        "How fast expand, hide, and spring animations run.",
        "Швидкість анімацій розгортання, приховування та пружин.",
        "Скорость анимаций раскрытия, скрытия и пружин.",
    ),
    "Themes.BackdropMaterial": (
        "Frosted backdrop behind the island: acrylic, blur, mica, solid, or none.",
        "Підложка за островом: acrylic, blur, mica, solid або none.",
        "Подложка за островом: acrylic, blur, mica, solid или none.",
    ),
    "Themes.BackdropTint": (
        "How strongly the pill color tints the frosted backdrop.",
        "Наскільки сильно колір пігулки тонує підложку.",
        "Насколько сильно цвет таблетки тонирует подложку.",
    ),
    "Themes.BackdropFillOpacity": (
        "Opacity of the frosted backdrop layer (higher = more solid).",
        "Непрозорість шару підложки (більше = щільніше).",
        "Непрозрачность слоя подложки (больше = плотнее).",
    ),
    "Themes.PillOpacity": (
        "Overall opacity of the island surface.",
        "Загальна непрозорість поверхні острова.",
        "Общая непрозрачность поверхности острова.",
    ),
    "Themes.TintIntensity": (
        "Strength of color tint on the island fill.",
        "Сила кольорового тону заливки острова.",
        "Сила цветового тона заливки острова.",
    ),
    "Themes.TextScale": (
        "Scale all island text relative to the default size.",
        "Масштаб усього тексту острова відносно стандартного.",
        "Масштаб всего текста острова относительно стандартного.",
    ),
    "Themes.AdaptiveTheme": (
        "Sample the wallpaper near the island and adapt pill and text colors.",
        "Брати колір шпалер біля острова й підлаштовувати пігулку та текст.",
        "Брать цвет обоев у острова и подстраивать таблетку и текст.",
    ),
    "Themes.ThemePreset": (
        "Built-in color preset, or custom colors below.",
        "Готова палітра кольорів або власні кольори нижче.",
        "Готовая палитра цветов или свои цвета ниже.",
    ),
    "Themes.AccentColorMode": (
        "Accent from system, auto from media art, or a custom hex.",
        "Акцент із системи, авто з обкладинки медіа чи власний hex.",
        "Акцент из системы, авто с обложки медиа или свой hex.",
    ),
    "Themes.CustomAccentHex": (
        "Custom accent color when Accent mode is Custom.",
        "Власний акцентний колір, коли режим Акценту — Custom.",
        "Свой акцентный цвет, когда режим Акцента — Custom.",
    ),
    "Themes.AccentBloom": (
        "Glow strength of the accent bloom on the surface.",
        "Сила світіння акцентного bloom на поверхні.",
        "Сила свечения акцентного bloom на поверхности.",
    ),
    "Themes.MaterialDepth": (
        "Subtle depth layers and bloom on the pill surface.",
        "Легка глибина й bloom на поверхні пігулки.",
        "Лёгкая глубина и bloom на поверхности таблетки.",
    ),
    "Themes.DropShadow": (
        "Soft drop shadow under the island.",
        "М’яка тінь під островом.",
        "Мягкая тень под островом.",
    ),
    "Themes.ClockAccentGlow": (
        "Accent glow on the clock digits.",
        "Акцентне світіння цифр годинника.",
        "Акцентное свечение цифр часов.",
    ),
    "Themes.ContourBorderMode": (
        "Island outline: default hex, follow accent, or none.",
        "Контур острова: hex за замовчуванням, акцент або без.",
        "Контур острова: hex по умолчанию, акцент или без.",
    ),
    "Themes.ContourBorderHex": (
        "Border color when contour mode uses the default hex.",
        "Колір контуру, коли режим використовує hex за замовчуванням.",
        "Цвет контура, когда режим использует hex по умолчанию.",
    ),
    "Themes.PillBgColor": (
        "Choose the pill background. Editing this color selects Custom and turns off the adaptive theme.",
        "Колір фону пігулки. Зміна кольору вмикає власну тему й вимикає адаптивну.",
        "Цвет фона острова. При изменении цвета включается своя тема и отключается адаптивная.",
    ),
    "Themes.TextPrimaryColor": (
        "Choose the main text color. Editing this color selects Custom and turns off the adaptive theme.",
        "Колір основного тексту. Зміна кольору вмикає власну тему й вимикає адаптивну.",
        "Цвет основного текста. При изменении цвета включается своя тема и отключается адаптивная.",
    ),
    "Themes.TextSecondaryColor": (
        "Choose the secondary text color. Editing this color selects Custom and turns off the adaptive theme.",
        "Колір другорядного тексту. Зміна кольору вмикає власну тему й вимикає адаптивну.",
        "Цвет второстепенного текста. При изменении цвета включается своя тема и отключается адаптивная.",
    ),
    "Themes.FontFamily": (
        "Choose an installed font for the island or use the system default.",
        "Виберіть встановлений шрифт для острова або залиште системний.",
        "Выберите установленный шрифт для острова или оставьте системный.",
    ),
    "Themes.CalendarAccent": (
        "Which accent drives calendar highlights.",
        "Який акцент підсвічує календар.",
        "Какой акцент подсвечивает календарь.",
    ),
    "Indicators.Alarm": (
        "Show an alarm icon on the right of the island while a timer or Windows alarm is active.",
        "Показувати іконку будильника праворуч від острова, поки активний таймер або будильник Windows.",
        "Показывать иконку будильника справа от острова, пока активен таймер или будильник Windows.",
    ),
    "Indicators.Gps": (
        "Show a GPS icon on the right of the island while location is in use.",
        "Показувати іконку GPS праворуч від острова, поки використовується геолокація.",
        "Показывать иконку GPS справа от острова, пока используется геолокация.",
    ),
    "Indicators.PrivacyDots": (
        "Show microphone and camera icons on the right of the island while those devices are in use.",
        "Показувати іконки мікрофона і камери праворуч від острова, поки ці пристрої активні.",
        "Показывать иконки микрофона и камеры справа от острова, пока эти устройства активны.",
    ),
    "Indicators.PrivacyDotsMic": (
        "Show the microphone icon when the microphone is in use.",
        "Показувати іконку мікрофона, коли мікрофон активний.",
        "Показывать иконку микрофона, когда микрофон активен.",
    ),
    "Indicators.PrivacyDotsCam": (
        "Show the camera icon when the camera is in use.",
        "Показувати іконку камери, коли камера активна.",
        "Показывать иконку камеры, когда камера активна.",
    ),
    "General.Language": (
        "Language of the settings UI and island strings. Settings are available in English, Ukrainian, and Russian; other schema languages fall back to English in settings.",
        "Мова інтерфейсу налаштувань і рядків острова. Налаштування доступні англійською, українською та російською; інші мови схеми в налаштуваннях показуються англійською.",
        "Язык интерфейса настроек и строк острова. Настройки доступны на английском, украинском и русском; остальные языки схемы в настройках показываются на английском.",
    ),
    "General.PerformanceProfile": (
        "Balance visual quality and CPU/GPU cost. Balanced caps automatic refresh at 60 FPS, even on high-refresh monitors.",
        "Баланс якості зображення та навантаження CPU/GPU. Збалансований профіль обмежує автоматичну частоту до 60 FPS навіть на швидких моніторах.",
        "Баланс качества изображения и нагрузки CPU/GPU. Сбалансированный профиль ограничивает автоматическую частоту до 60 FPS даже на высокочастотных мониторах.",
    ),
    "General.LaunchAtStartup": (
        "Start Lux automatically when you sign in to Windows.",
        "Запускати Lux автоматично після входу в Windows.",
        "Запускать Lux автоматически после входа в Windows.",
    ),
    "app.version": (
        "Installed application version (read-only).",
        "Версія встановленої програми (лише перегляд).",
        "Версия установленной программы (только просмотр).",
    ),
}

# Module / shortcut keys — concise templates
MODULE_ON = (
    "Enable or disable this island module.",
    "Увімкнути або вимкнути цей модуль острова.",
    "Включить или выключить этот модуль острова.",
)

EXTRA = {
    "Modules.Media": ("Show Now Playing media on the island.", "Показувати Now Playing на острові.", "Показывать Now Playing на острове."),
    "Modules.MediaAutoExpand": ("Expand the island automatically when the track changes.", "Автоматично розгортати острів при зміні треку.", "Автоматически раскрывать остров при смене трека."),
    "Modules.MediaLikeBridge": ("Bridge like/dislike actions to the media player when supported.", "Міст like/dislike до плеєра, якщо підтримується.", "Мост like/dislike к плееру, если поддерживается."),
    "Modules.MediaLikeBridgePort": ("Local port for browser playback controls (127.0.0.1). Use the same port as the extension. Click the number to type a value.", "Локальний порт зв’язку з браузером (127.0.0.1). Вкажіть той самий порт, що й у розширенні. Натисніть на число, щоб змінити його.", "Локальный порт связи с браузером (127.0.0.1). Укажите тот же порт, что и в расширении. Нажмите на число, чтобы изменить его."),
    "Modules.MediaExpandBlocklist": ("Apps that should not trigger media auto-expand.", "Додатки, для яких не робити авторозгортання медіа.", "Приложения, для которых не делать автораскрытие медиа."),
    "Modules.Volume": ("Show volume HUD on the island.", "Показувати гучність на острові.", "Показывать громкость на острове."),
    "Modules.Clipboard": ("Show clipboard / screenshot toasts on the island.", "Показувати тости буфера / скріншотів на острові.", "Показывать тосты буфера / скриншотов на острове."),
    "Modules.Battery": ("Show low-battery alerts on the island.", "Показувати попередження про батарею на острові.", "Показывать предупреждения о батарее на острове."),
    "Modules.Progress": ("Show download and task progress on the island.", "Показувати прогрес завантажень і задач на острові.", "Показывать прогресс загрузок и задач на острове."),
    "Modules.StatusCountdownProgress": ("Thin countdown bar under short-lived status pills.", "Тонкий таймер під короткочасними статусними пігулками.", "Тонкий таймер под кратковременными статусными таблетками."),
    "Modules.CapsLock": ("Show a large A on the right of the island while Caps Lock is on.", "Показувати велику A праворуч від острова, поки Caps Lock увімкнений.", "Показывать большую A справа от острова, пока Caps Lock включён."),
    "Modules.NumLock": ("Show a large 1 on the right of the island while Num Lock is on.", "Показувати велику 1 праворуч від острова, поки Num Lock увімкнений.", "Показывать большую 1 справа от острова, пока Num Lock включён."),
    "Modules.Weather": ("Show weather in the idle strip.", "Показувати погоду в смужці простою.", "Показывать погоду в полоске простоя."),
    "Modules.WeatherCity": ("City name for weather lookup. A blank city does not use a default location unless IP location is allowed.", "Місто для погоди. Порожнє поле не підставляє місто за замовчуванням, доки не дозволено визначення за IP.", "Город для погоды. Пустое поле не подставляет город по умолчанию, пока не разрешено определение по IP."),
    "Modules.WeatherAllowIpLocation": ("Allow wttr.in to infer location from IP when city is blank.", "Дозволити wttr.in визначати місто за IP, якщо поле порожнє.", "Разрешить wttr.in определять город по IP, если поле пусто."),
    "Modules.WeatherFahrenheit": ("Show temperature in Fahrenheit instead of Celsius.", "Показувати температуру в °F замість °C.", "Показывать температуру в °F вместо °C."),
    "Modules.CalendarModule": ("Show calendar in the expanded island.", "Показувати календар у розгорнутому острові.", "Показывать календарь в раскрытом острове."),
    "Modules.HardwareMonitorModule": ("Show CPU/RAM/GPU metrics in the expanded island.", "Показувати CPU/RAM/GPU у розгорнутому острові.", "Показывать CPU/RAM/GPU в раскрытом острове."),
    "Modules.ShowMetricText": ("Show numeric metric labels next to hardware icons.", "Показувати числові підписи біля іконок моніторингу.", "Показывать числовые подписи рядом с иконками мониторинга."),
    "Modules.BluetoothIndicator": ("Show Bluetooth device connect toasts.", "Показувати тости підключення Bluetooth.", "Показывать тосты подключения Bluetooth."),
    "Modules.BluetoothShowBattery": ("Show Bluetooth accessory battery when available.", "Показувати заряд Bluetooth-аксесуара, якщо відомо.", "Показывать заряд Bluetooth-аксессуара, если известно."),
    "Modules.DoNotDisturbIndicator": ("Show Do Not Disturb status on the island.", "Показувати статус «Не турбувати» на острові.", "Показывать статус «Не беспокоить» на острове."),
    "Modules.NotificationRespectDnD": ("Suppress notification toasts while Do Not Disturb is on.", "Не показувати сповіщення, коли увімкнено «Не турбувати».", "Не показывать уведомления, когда включено «Не беспокоить»."),
    "Modules.Notifications": ("Show Windows notifications on the island. They stay until you close them.", "Показувати сповіщення Windows на острові. Вони лишаються, поки ви їх не закриєте.", "Показывать уведомления Windows на острове. Они остаются, пока вы их не закроете."),
    "Events.NewYear": ("Turn on New Year on the expanded island: snow, frost, snowflakes, tinsel, garland, and toys. Off returns the island to the stock look.", "Увімкнути Новий рік на розкритому острові: сніг, іній, сніжинки, мішура, гірлянда й іграшки. Вимкнення повертає стоковий вигляд.", "Включить Новый год на раскрытом острове: снег, иней, снежинки, мишура, гирлянда и игрушки. Выключение возвращает стоковый вид."),
    "Modules.MessengerApps": ("App names treated as messenger notifications (comma-separated).", "Назви месенджерів через кому для правильної класифікації.", "Имена мессенджеров через запятую для классификации."),
    "Modules.TimerModule": ("Focus / pomodoro timer on the island.", "Таймер фокусу / помодоро на острові.", "Таймер фокуса / помодоро на острове."),
    "Modules.TimerContourProgress": ("Draw focus progress on the island contour.", "Малювати прогрес фокусу на контурі острова.", "Рисовать прогресс фокуса на контуре острова."),
    "Modules.MediaPillClock": ("Show the clock on the collapsed media pill.", "Показувати годинник на згорнутій медіа-пігулці.", "Показывать часы на свёрнутой медиа-таблетке."),
    "Modules.MediaPillDate": ("Show the date on the collapsed media pill.", "Показувати дату на згорнутій медіа-пігулці.", "Показывать дату на свёрнутой медиа-таблетке."),
    "Modules.ClockFormat": ("12-hour or 24-hour clock format.", "Формат годинника 12 або 24 години.", "Формат часов 12 или 24 часа."),
    "Modules.DateFormat": ("Date format below the clock on the dashboard and in the player.", "Формат дати під годинником на панелі та в плеєрі.", "Формат даты под часами на панели и в плеере."),
    "Modules.ShowSeconds": ("Include seconds in the clock.", "Показувати секунди на годиннику.", "Показывать секунды на часах."),
    "Modules.FirstDayOfWeek": ("First day of the week in the calendar.", "Перший день тижня в календарі.", "Первый день недели в календаре."),
    "Modules.QuickLookup": ("Enable Quick Lookup overlay and its hotkey.", "Увімкнути швидкий пошук і його гарячу клавішу.", "Включить быстрый поиск и его горячую клавишу."),
    "Modules.Lyrics": ("Fetch and show song lyrics.", "Завантажувати й показувати текст пісні.", "Загружать и показывать текст песни."),
    "Modules.KaraokeLyrics": ("Highlight the current lyric line in karaoke style, including the collapsed pill. Auto-hide stays off while collapsed karaoke lyrics are showing.", "Підсвічувати поточний рядок у стилі караоке, зокрема на згорнутій пігулці. Автоприховування вимкнене, поки на згорнутій пігулці видно караоке-текст.", "Подсвечивать текущую строку в стиле караоке, в том числе на свёрнутой таблетке. Автоскрытие выключено, пока на свёрнутой таблетке виден караоке-текст."),
    "Modules.KaraokeLetterGlow": ("Letter-by-letter glow while karaoke lyrics advance.", "Світіння літер під час караоке-рядка.", "Свечение букв во время караоке-строки."),
    "Modules.LyricsNeighborLinesVisible": ("Show previous and next lyric lines around the current one.", "Показувати сусідні рядки тексту навколо поточного.", "Показывать соседние строки текста вокруг текущей."),
    "Modules.LyricsOffsetMs": ("Manual lyrics sync offset in milliseconds.", "Зсув синхронізації тексту в мілісекундах.", "Сдвиг синхронизации текста в миллисекундах."),
    "Modules.LyricsOffsetBluetoothMs": ("Extra lyrics offset when audio is on Bluetooth.", "Додатковий зсув тексту для Bluetooth-аудіо.", "Дополнительный сдвиг текста для Bluetooth-аудио."),
    "Modules.LyricsCache": ("Cache downloaded lyrics on disk.", "Кешувати завантажений текст на диску.", "Кэшировать загруженный текст на диске."),
    "Modules.LyricsCacheMaxMB": ("Maximum disk size for the lyrics cache.", "Максимальний розмір кешу текстів на диску.", "Максимальный размер кэша текстов на диске."),
    "Modules.CollapsedLyrics": ("Show lyrics on the collapsed media pill. With karaoke on, the current line fills as the song plays.", "Показувати текст на згорнутій медіа-пігулці. З караоке рядок заповнюється під час відтворення.", "Показывать текст на свёрнутой медиа-таблетке. С караоке строка заполняется во время воспроизведения."),
    "Modules.LyricsPinnedFirst": ("Prefer the lyrics tab when opening expanded media.", "Відкривати розгорнуте медіа з вкладки тексту.", "Открывать раскрытое медиа со вкладки текста."),
    "Modules.MediaTabLyrics": ("Show the Lyrics tab in expanded media.", "Показувати вкладку тексту в розгорнутому медіа.", "Показывать вкладку текста в раскрытом медиа."),
    "Modules.FileTrayModule": ("File drop tray on the island.", "Лоток файлів на острові.", "Лоток файлов на острове."),
    "Modules.FileTrayMaxItems": ("Maximum items kept in the file tray.", "Максимум елементів у лотку файлів.", "Максимум элементов в лотке файлов."),
    "Modules.FileTrayPersist": ("Remember file tray items across restarts.", "Зберігати лоток файлів між перезапусками.", "Сохранять лоток файлов между перезапусками."),
    "Modules.GameOverlay": ("Show lightweight game performance overlay metrics.", "Показувати легкі метрики ігрового оверлея.", "Показывать лёгкие метрики игрового оверлея."),
    "Modules.GameOverlayShowFps": ("Include FPS in the game overlay.", "Показувати FPS в ігровому оверлеї.", "Показывать FPS в игровом оверлее."),
    "Modules.GameOverlayShowCpu": ("Include CPU in the game overlay.", "Показувати CPU в ігровому оверлеї.", "Показывать CPU в игровом оверлее."),
    "Modules.GameOverlayShowGpu": ("Include GPU in the game overlay.", "Показувати GPU в ігровому оверлеї.", "Показывать GPU в игровом оверлее."),
    "Modules.GameOverlayShowRam": ("Include RAM in the game overlay.", "Показувати RAM в ігровому оверлеї.", "Показывать RAM в игровом оверлее."),
    "Modules.GameOverlayShowDisk": ("Include disk in the game overlay.", "Показувати диск в ігровому оверлеї.", "Показывать диск в игровом оверлее."),
    "Modules.GameOverlayCompact": ("Use a more compact game overlay layout.", "Компактніший вигляд ігрового оверлея.", "Более компактный вид игрового оверлея."),
    "Shortcuts.LookupModifiers": ("Modifier keys for the Quick Lookup hotkey.", "Модифікатори для гарячої клавіші швидкого пошуку.", "Модификаторы для горячей клавиши быстрого поиска."),
    "Shortcuts.LookupKey": ("Key for the Quick Lookup hotkey (e.g. Space).", "Клавіша швидкого пошуку (наприклад Space).", "Клавиша быстрого поиска (например Space)."),
    "Shortcuts.HideShowHotkeyEnabled": ("Enable the hotkey that hides or shows the island.", "Увімкнути гарячу клавішу сховати/показати острів.", "Включить горячую клавишу скрыть/показать остров."),
    "Shortcuts.HideShowModifiers": ("Modifier keys for the hide/show island hotkey.", "Модифікатори для гарячої клавіші сховати/показати.", "Модификаторы для горячей клавиши скрыть/показать."),
    "Shortcuts.HideShowKey": ("Key for the hide/show island hotkey.", "Клавіша сховати/показати острів.", "Клавиша скрыть/показать остров."),
}

HELP.update(EXTRA)

GROUPS = {
    "General": ("Language, startup, and performance.", "Мова, автозапуск і продуктивність.", "Язык, автозапуск и производительность."),
    "Appearance": ("Position, size, shape, and monitor.", "Позиція, розмір, форма та монітор.", "Позиция, размер, форма и монитор."),
    "Themes": ("Colors, backdrop, and visual materials.", "Кольори, підложка та матеріали.", "Цвета, подложка и материалы."),
    "Animations": ("Motion style, speed, and frame rate.", "Стиль, швидкість і частота анімацій.", "Стиль, скорость и частота анимаций."),
    "Behavior": ("Topmost, auto-hide, expand, and click-through.", "Поверх вікон, автоприховування, розкриття.", "Поверх окон, автоскрытие, раскрытие."),
    "Shortcuts": ("Global hotkeys for lookup and hide/show.", "Глобальні гарячі клавіші пошуку та сховати/показати.", "Глобальные горячие клавиши поиска и скрыть/показать."),
    "Modules": ("Feature modules shown on the island.", "Модулі функцій на острові.", "Модули функций на острове."),
    "Events": ("Seasonal looks on the island.", "Святкові вигляди острова.", "Праздничный вид острова."),
    "Indicators": ("Mic, camera, GPS, and alarm icons on the island.", "Іконки мікрофона, камери, GPS і будильника на острові.", "Иконки микрофона, камеры, GPS и будильника на острове."),
    "Runtime": ("Internal runtime options.", "Службові параметри часу виконання.", "Служебные параметры времени выполнения."),
}


def esc(s: str) -> str:
    return s.replace("\\", "\\\\").replace('"', '\\"')


def emit_pick(en, uk, ru) -> str:
    return f'Pick(lang, L"{esc(en)}", L"{esc(uk)}", L"{esc(ru)}")'


def render_header(schema_keys: list[str]) -> str:
    sorted_keys = sorted(schema_keys)

    lines: list[str] = [
        "// SPDX-License-Identifier: GPL-3.0-only",
        "// Copyright (c) 2026 Averixor and contributors.",
        "// See LICENSE, LICENSE-MIT and NOTICE in the repository root.",
        "",
        "// Generated by scripts/_gen_setting_help.py — do not hand-edit.",
        "// Fragment included from settings_ui_loc.h inside namespace SettingsUiLoc.",
        "// When clangd opens this file alone, pull the parent so Lang/Pick/SettingGroup exist.",
        "#if !defined(SETTINGS_UI_HELP_FRAGMENT)",
        "#pragma once",
        '#include "settings_ui_loc.h"',
        "#else",
        "",
        "inline const wchar_t* GroupHelp(Lang lang, SettingGroup g) {",
        "  switch (g) {",
    ]

    for name, (en, uk, ru) in GROUPS.items():
        lines.append(f"  case SettingGroup::{name}:")
        lines.append(f"    return {emit_pick(en, uk, ru)};")

    lines.extend(
        [
            "  }",
            "  // Exhaustive: new SettingGroup values must get a GroupHelp case.",
            '  return Pick(lang, L"Other settings.", L"Інші налаштування.", L"Прочие настройки.");',
            "}",
            "",
            "struct SettingHelpEntry {",
            "  const wchar_t* key;",
            "  const wchar_t* en;",
            "  const wchar_t* uk;",
            "  const wchar_t* ru;",
            "};",
            "",
            "inline constexpr SettingHelpEntry kSettingHelpEntries[] = {",
        ]
    )

    for key in sorted_keys:
        en, uk, ru = HELP[key]
        lines.append(f'    {{L"{esc(key)}", L"{esc(en)}", L"{esc(uk)}", L"{esc(ru)}"}},')

    lines.extend(
        [
            "};",
            "",
            "inline const wchar_t* SettingHelp(Lang lang, const wchar_t* key) {",
            "  if (!key || !key[0]) {",
            f'    return {emit_pick("Setting", "Налаштування", "Настройка")};',
            "  }",
            "  const SettingHelpEntry* begin = kSettingHelpEntries;",
            "  const SettingHelpEntry* end =",
            "      kSettingHelpEntries + sizeof(kSettingHelpEntries) / sizeof(kSettingHelpEntries[0]);",
            "  while (begin < end) {",
            "    const SettingHelpEntry* mid = begin + (end - begin) / 2;",
            "    const int cmp = wcscmp(mid->key, key);",
            "    if (cmp < 0) {",
            "      begin = mid + 1;",
            "    } else if (cmp > 0) {",
            "      end = mid;",
            "    } else {",
            "      return Pick(lang, mid->en, mid->uk, mid->ru);",
            "    }",
            "  }",
            f'  return {emit_pick("No description yet.", "Опису ще немає.", "Описания пока нет.")};',
            "}",
            "#endif  // SETTINGS_UI_HELP_FRAGMENT",
            "",
        ]
    )

    return "\n".join(lines)



def main() -> None:
    import argparse
    import re

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Check without rewriting the generated header")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    keys = (root / "app/settings_schema.h").read_text(encoding="utf-8")
    schema_keys = re.findall(r'\{L"([A-Za-z][A-Za-z0-9_.]*)"\s*,\s*SettingType::', keys)
    if not schema_keys or len(set(schema_keys)) != len(schema_keys):
        raise SystemExit("Missing or duplicate schema keys")
    missing = [k for k in schema_keys if k not in HELP or len(HELP[k]) != 3
               or not all(text.strip() for text in HELP[k])]
    if missing:
        raise SystemExit("Missing EN/UK/RU help for: " + ", ".join(missing))

    loc = (root / "app/settings_ui_loc.h").read_text(encoding="utf-8")
    labels = loc.split("inline const wchar_t* SettingLabel(", 1)[1].split(
        "inline const wchar_t* BackdropLabel(", 1)[0]
    labelled = set(re.findall(r'wcscmp\(key,\s*L"([^"]+)"\)', labels))
    missing = set(schema_keys) - labelled
    if missing:
        raise SystemExit("Missing label for: " + ", ".join(sorted(missing)))

    out = root / "app/settings_ui_help.inc.h"
    expected = render_header(schema_keys)
    if args.check:
        if out.read_text(encoding="utf-8") != expected:
            raise SystemExit("Generated help is stale; run scripts/_gen_setting_help.py")
        print(f"OK: schema labels and generated help ({len(schema_keys)} keys)")
    else:
        out.write_text(expected, encoding="utf-8")
        print(f"Wrote {out} ({len(schema_keys)} keys)")


if __name__ == "__main__":
    main()
