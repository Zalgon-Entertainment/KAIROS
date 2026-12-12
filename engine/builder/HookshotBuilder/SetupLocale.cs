using System.Globalization;

namespace HookshotBuilder;

sealed record SetupLocale(string Tag, string Name)
{
    public override string ToString() => Name;
    public CultureInfo Culture => CultureInfo.GetCultureInfo(Tag);
    public bool RightToLeft => Culture.TextInfo.IsRightToLeft;
    public static readonly SetupLocale[] Choices =
    {
        new("en-US", "English"), new("de-DE", "Deutsch"), new("fr-FR", "Français"),
        new("es-ES", "Español"), new("it-IT", "Italiano"), new("ar", "العربية"),
    };
    public static SetupLocale Default() => Choices.FirstOrDefault(l =>
        l.Culture.TwoLetterISOLanguageName == CultureInfo.CurrentUICulture.TwoLetterISOLanguageName) ?? Choices[0];

    public string Text(string german, string english)
    {
        if (Tag == "de-DE") return german;
        if (!Copy.TryGetValue(english, out var copy)) return english;
        return Tag switch { "fr-FR" => copy.Fr, "es-ES" => copy.Es, "it-IT" => copy.It, "ar" => copy.Ar, _ => english };
    }

    static readonly Dictionary<string, (string Fr, string Es, string It, string Ar)> Copy = new()
    {
        ["Set up KAIROS"] = ("Installer KAIROS", "Instalar KAIROS", "Configura KAIROS", "إعداد KAIROS"),
        ["Choose your own .nup and a destination. KAIROS builds the port here on this PC."] =
            ("Choisissez votre fichier .nup et le dossier où créer KAIROS.", "Selecciona tu archivo .nup y la carpeta de instalación.", "Scegli il tuo file .nup e la cartella di installazione.", "اختر ملف .nup الخاص بك ومجلد التثبيت."),
        ["Source file"] = ("Fichier source", "Archivo de origen", "File di origine", "الملف المصدر"),
        ["Choose .nup"] = ("Choisir un fichier .nup", "Elegir .nup", "Scegli .nup", "اختيار ملف .nup"),
        ["Drag a file here"] = ("Déposez un fichier ici", "Arrastra un archivo aquí", "Trascina un file qui", "اسحب الملف إلى هنا"),
        ["Choose your .nup"] = ("Choisir votre fichier .nup", "Seleccionar tu archivo .nup", "Scegli il tuo file .nup", "اختيار ملف .nup الخاص بك"),
        ["Game file (*.nup)|*.nup"] = ("Fichier du jeu (*.nup)|*.nup", "Archivo del juego (*.nup)|*.nup", "File di gioco (*.nup)|*.nup", "ملف اللعبة (*.nup)|*.nup"),
        ["Select your own .nup to check its version and continue."] =
            ("Choisissez votre fichier .nup pour en vérifier la version.", "Selecciona tu archivo .nup para comprobar la versión.", "Scegli il tuo file .nup per verificarne la versione.", "اختر ملف .nup للتحقق من إصداره."),
        ["Install folder"] = ("Dossier d’installation", "Carpeta de instalación", "Cartella di installazione", "مجلد التثبيت"),
        ["Choose the game folder"] = ("Choisir le dossier du jeu", "Seleccionar la carpeta del juego", "Scegli la cartella del gioco", "اختيار مجلد اللعبة"),
        ["Choose the build workspace"] = ("Choisir le dossier de travail", "Seleccionar la carpeta de trabajo", "Scegli la cartella di lavoro", "اختيار مجلد العمل"),
        ["Change"] = ("Modifier", "Cambiar", "Modifica", "تغيير"),
        ["Game language"] = ("Langue du jeu", "Idioma del juego", "Lingua del gioco", "لغة اللعبة"),
        ["Build options"] = ("Options de compilation", "Opciones de compilación", "Opzioni di compilazione", "خيارات البناء"),
        ["Change workspace"] = ("Changer de dossier de travail", "Cambiar carpeta de trabajo", "Cambia cartella di lavoro", "تغيير مجلد العمل"),
        ["Use automatic"] = ("Choix automatique", "Elegir automáticamente", "Scelta automatica", "اختيار تلقائي"),
        ["Parallel compilers"] = ("Compilations simultanées", "Compilaciones simultáneas", "Compilazioni simultanee", "مهام الترجمة المتوازية"),
        ["Prepare shaders during setup"] = ("Préparer les shaders pendant l’installation", "Preparar los shaders durante la instalación", "Prepara gli shader durante l’installazione", "تحضير المظللات أثناء التثبيت"),
        ["Include NVIDIA DLSS"] = ("Inclure NVIDIA DLSS", "Incluir NVIDIA DLSS", "Includi NVIDIA DLSS", "إضافة NVIDIA DLSS"),
        ["Include AMD FSR 4"] = ("Inclure AMD FSR 4", "Incluir AMD FSR 4", "Includi AMD FSR 4", "إضافة AMD FSR 4"),
        ["Optional downloads. KAIROS asks for your consent before downloading either."] =
            ("Téléchargements facultatifs, soumis à votre accord.", "Descargas opcionales. Se requiere tu autorización.", "Download facoltativi. Ti sarà chiesto il consenso.", "تنزيلات اختيارية بعد موافقتك."),
        ["Apply code patches from the mods folder"] = ("Appliquer les correctifs du dossier des mods", "Aplicar parches de la carpeta de mods", "Applica le patch dalla cartella delle mod", "تطبيق تصحيحات مجلد التعديلات"),
        ["View patches"] = ("Voir les correctifs", "Ver parches", "Mostra patch", "عرض التصحيحات"),
        ["Use romfs / exefs folders"] = ("Utiliser les dossiers romfs et exefs", "Usar carpetas romfs y exefs", "Usa le cartelle romfs ed exefs", "استخدام مجلدي romfs و exefs"),
        ["This PC"] = ("Ce PC", "Este PC", "Questo PC", "هذا الكمبيوتر"),
        ["Build environment found"] = ("Outils disponibles", "Herramientas disponibles", "Strumenti disponibili", "أدوات البناء متوفرة"),
        ["Open the builder from its setup folder to find its build tools."] =
            ("Ouvrez l’application depuis son dossier d’installation.", "Abre el instalador desde su carpeta de instalación.", "Apri il programma dalla sua cartella di installazione.", "افتح برنامج البناء من مجلد الإعداد."),
        ["Detecting hardware…"] = ("Détection du matériel…", "Detectando el hardware…", "Rilevamento dell’hardware…", "جارٍ التعرف على الأجهزة…"),
        ["Graphics adapter unavailable"] = ("Carte graphique non détectée", "Tarjeta gráfica no detectada", "Scheda grafica non rilevata", "لم تُكتشف بطاقة الرسومات"),
        ["Shared or unknown graphics memory"] = ("Mémoire graphique partagée ou inconnue", "Memoria gráfica compartida o desconocida", "Memoria grafica condivisa o sconosciuta", "ذاكرة رسومات مشتركة أو غير معروفة"),
        ["{0} CPU threads and {1:0.#} GiB RAM"] = ("{0} threads CPU et {1:0.#} Gio de RAM", "{0} hilos de CPU y {1:0.#} GiB de RAM", "{0} thread CPU e {1:0.#} GiB di RAM", "{0} مسارات للمعالج و{1:0.#} غيغابايت RAM"),
        ["Automatically up to {0} compilers at once"] =
            ("Jusqu’à {0} compilations simultanées", "Hasta {0} compilaciones simultáneas", "Fino a {0} compilazioni simultanee", "حتى {0} مهام ترجمة متوازية تلقائياً"),
        ["{0} compilers selected manually"] =
            ("{0} compilations choisies manuellement", "{0} compilaciones elegidas manualmente", "{0} compilazioni scelte manualmente", "تم اختيار {0} مهام ترجمة يدوياً"),
        ["Compiler count from the build environment"] =
            ("Parallélisme défini par l’environnement", "Paralelismo definido por el entorno", "Parallelismo impostato dall’ambiente", "عدد المهام مضبوط في بيئة البناء"),
        ["This KAIROS build requires a CPU with AVX2."] =
            ("Cette version de KAIROS nécessite un processeur AVX2.", "Esta versión de KAIROS requiere una CPU con AVX2.", "Questa versione di KAIROS richiede una CPU con AVX2.", "تتطلب هذه النسخة من KAIROS معالجاً يدعم AVX2."),
        ["RTX detected. DLSS is available in Build options."] =
            ("Carte RTX détectée. DLSS est proposé dans les options.", "RTX detectada. DLSS está en las opciones de compilación.", "RTX rilevata. DLSS è nelle opzioni di compilazione.", "اكتُشفت بطاقة RTX. يتوفر DLSS ضمن خيارات البناء."),
        ["AMD detected. FSR 4 can be included. The driver reports support when KAIROS starts."] =
            ("Carte AMD détectée. FSR 4 est facultatif. Le pilote signale sa compatibilité au lancement.", "AMD detectada. FSR 4 es opcional. El controlador indica la compatibilidad al iniciar.", "AMD rilevata. FSR 4 è facoltativo. Il driver segnala la compatibilità all’avvio.", "اكتُشفت بطاقة AMD. يمكن إضافة FSR 4، ويحدد برنامج التشغيل دعمه عند البدء."),
        ["Vulkan compatibility is checked during shader preparation."] =
            ("La compatibilité Vulkan est vérifiée pendant la préparation des shaders.", "La compatibilidad con Vulkan se comprueba al preparar los shaders.", "La compatibilità Vulkan viene verificata preparando gli shader.", "يُتحقق من توافق Vulkan أثناء تحضير المظللات."),
        ["Build KAIROS"] = ("Créer KAIROS", "Compilar KAIROS", "Crea KAIROS", "بناء KAIROS"),
        ["Checking…"] = ("Vérification…", "Comprobando…", "Verifica…", "جارٍ التحقق…"),
        ["Compatible"] = ("Compatible", "Compatible", "Compatibile", "متوافق"),
        ["Different version"] = ("Version différente", "Versión distinta", "Versione diversa", "إصدار مختلف"),
        ["File unreadable"] = ("Fichier illisible", "Archivo ilegible", "File illeggibile", "تعذرت قراءة الملف"),
        ["{0:0.#} GiB free on {1}. Allow 45 GiB for setup."] =
            ("{0:0.#} Gio libres sur {1}. Prévoyez 45 Gio.", "{0:0.#} GiB libres en {1}. Reserva 45 GiB.", "{0:0.#} GiB liberi su {1}. Prevedi 45 GiB.", "{0:0.#} غيغابايت متاحة على {1}. يُنصح بتوفير 45 غيغابايت."),
        ["Build workspace on {0} with {1:0.#} GiB free."] =
            ("Dossier de travail sur {0}, {1:0.#} Gio libres.", "Carpeta de trabajo en {0}, {1:0.#} GiB libres.", "Cartella di lavoro su {0}, {1:0.#} GiB liberi.", "مجلد العمل على {0}، والمتاح {1:0.#} غيغابايت."),
        ["Destination space unavailable."] =
            ("Espace libre inconnu.", "Espacio libre desconocido.", "Spazio libero sconosciuto.", "المساحة المتاحة غير معروفة."),
        ["Workspace {0}. Allow about 4 GiB for build files."] =
            ("Dossier de travail {0}. Prévoyez environ 4 Gio.", "Carpeta de trabajo {0}. Reserva unos 4 GiB.", "Cartella di lavoro {0}. Prevedi circa 4 GiB.", "مجلد العمل {0}. يُنصح بتوفير نحو 4 غيغابايت."),
        ["Files"] = ("Fichiers", "Archivos", "File", "الملفات"),
        ["Build"] = ("Création", "Compilar", "Crea", "البناء"),
        ["Play"] = ("Jouer", "Jugar", "Gioca", "اللعب"),
    };
}
