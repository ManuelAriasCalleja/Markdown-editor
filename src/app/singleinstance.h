/// \file
/// \brief Varias instancias coordinadas: entregar archivos a la última y traspasar pestañas.
#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QThread>

#include <functional>
#include <memory>
#include <optional>

/// \brief Servidor local de cada instancia, cliente de las demás y registro compartido.
///
/// Cada instancia escucha en un socket propio (`instanceName`) y se anota, por orden
/// de creación, en un fichero de registro. Al abrir un `.md` desde el explorador, el
/// proceso nuevo no construye ventana: se lo entrega a **la última instancia creada**
/// (`sendToLatest`) y sale. «Abrir en una nueva ventana» lanza una instancia más
/// (`--new-window`), que pasa a ser la última y avisa a la de origen (`kAdopted`) para
/// que cierre la pestaña traspasada.
///
/// El servidor vive en su propio hilo, que contesta aunque la ventana esté ocupada (cargando un
/// documento grande) o colgada, con lo último que se le dijo por setOpenFiles(). Así quien pregunta
/// sabe a qué atenerse sin esperar. Los mensajes se siguen atendiendo en el hilo de este objeto.
class SingleInstance : public QObject
{
    Q_OBJECT

public:
    /// \brief Mensaje entre instancias: una orden y sus argumentos.
    struct Message {
        QString command;
        QStringList args;
    };
    /// Abrir `args` en pestañas y traer la ventana al frente (sin argumentos, solo al frente).
    static inline const QString kOpen = QStringLiteral("open");
    /// El documento `args[0]` ya vive en otra ventana: cerrar su pestaña aquí.
    static inline const QString kAdopted = QStringLiteral("adopted");
    /// Pregunta: ¿cuáles de `args` tienes abiertos? Se contesta con `kReply` por el mismo
    /// socket (ver setOpenFilesProvider); no llega a messageReceived.
    static inline const QString kQueryOpen = QStringLiteral("query-open");
    /// Respuesta a una pregunta: los `args` que sí tiene abiertos.
    static inline const QString kReply = QStringLiteral("reply");
    /// Lo mismo, pero la ventana está ocupada y ahora no puede abrir nada. Si vuelve en sí con la
    /// conexión abierta, manda después un kReply.
    static inline const QString kBusy = QStringLiteral("busy");

    /// \brief Opciones de la línea de comandos.
    struct LaunchArgs {
        QStringList paths;        ///< archivos, ya absolutos
        bool newWindow = false;   ///< `--new-window`: ser una instancia propia, sin entregar a otra
        int cursor = -1;          ///< `--cursor=N`: posición del cursor en el primer archivo
        QString handoffFrom;      ///< `--handoff-from=NOMBRE`: instancia que debe cerrar la pestaña
    };

    explicit SingleInstance(QObject *parent = nullptr);
    ~SingleInstance() override;

    /// \brief Interpreta los argumentos (sin el nombre del programa). Las rutas se hacen
    /// absolutas aquí: el directorio de trabajo de ESTE proceso no es el de quien las
    /// recibe. Una opción desconocida se ignora; tras `--` todo son rutas.
    static LaunchArgs parseArguments(const QStringList &args);

    /// \brief Argumentos con los que relanzar el programa para atender los `messages` que
    /// quedaron sin abrir al cerrarse, o nada si no hace falta. Una petición sin rutas
    /// también cuenta: alguien lanzó el programa y espera una ventana.
    static std::optional<QStringList> relaunchArguments(const QList<Message> &messages);

    /// \brief Socket de la instancia de este proceso (por usuario y PID): una ruta en la
    /// carpeta del registro, para que lo encuentre también un proceso con otra carpeta
    /// temporal, que es donde Qt pone los que solo llevan nombre.
    static QString instanceName(qint64 pid);
    /// \brief Fichero de registro por defecto, en un directorio **privado del usuario**
    /// (`XDG_RUNTIME_DIR` o, a falta de él, una carpeta 0700 propia bajo la temporal,
    /// comprobando que el dueño es el usuario). Vacío si no hay dónde ponerlo con
    /// garantías: sin registro no hay entrega entre instancias, nunca una ruta ajena.
    static QString registryFile();

    /// \brief Serializa un mensaje para el socket (puro, para los tests).
    static QByteArray encode(const Message &message);
    /// \brief Inversa de encode(). Un mensaje corrupto o incompleto devuelve falso.
    static bool decode(const QByteArray &data, Message &message);

    /// \brief Instancias registradas, de la más antigua a la más reciente.
    static QStringList registeredNames(const QString &registry = registryFile());

    /// \brief ¿Hay otra instancia viva anterior a `self`? Comprueba que aceptan la conexión
    /// (las entradas huérfanas de un cierre anómalo no cuentan, y se retiran). Las posteriores
    /// no cuentan: de dos arrancadas a la vez, cada una vería a la otra y ninguna se haría
    /// cargo de la sesión.
    static bool earlierInstancesAlive(const QString &self,
                                      const QString &registry = registryFile(),
                                      int timeoutMs = 300);

    /// \brief ¿Tiene abierto `path` otra instancia que no sea `self`? Una que no conteste a tiempo
    /// cuenta como que no.
    static bool isOpenInAnother(const QString &path, const QString &self,
                                const QString &registry = registryFile(), int timeoutMs = 1500);

    /// \brief Entrega a las instancias la petición de abrir `paths`, sin duplicar: lo que
    /// una instancia ya tiene abierto va a ELLA (que lo trae al frente), y el resto a la
    /// última creada que conteste. Sin rutas, solo trae al frente a esa.
    /// `timeoutMs` es el tiempo TOTAL que puede bloquear, repartido entre las instancias:
    /// una colgada no multiplica la espera. Las ocupadas también dicen lo que tienen abierto, así
    /// que solo se las espera, casi hasta agotarlo, si no hay otra a la que darle el resto.
    /// \param leftover rutas que no se pudieron entregar a nadie (no hay instancia viva, o
    /// ninguna que pueda abrirlas): las abre quien llama.
    /// \return verdadero si la petición entera quedó entregada.
    static bool deliverPaths(const QStringList &paths, QStringList *leftover = nullptr,
                             const QString &registry = registryFile(), int timeoutMs = 5000);

    /// \brief Cómo contesta esta instancia a kQueryOpen mientras no está ocupada: dado un
    /// conjunto de rutas, cuáles tiene abiertas. Sin él, contesta que ninguna.
    void setOpenFilesProvider(std::function<QStringList(const QStringList &)> provider)
    {
        m_openFiles = std::move(provider);
    }
    /// \brief Los archivos que tiene abiertos o está abriendo, para contestar si está ocupada. Hay
    /// que decirlo cada vez que cambien, y antes de empezar a abrir uno.
    void setOpenFiles(const QStringList &paths);

    /// \brief Entrega `message` a la instancia `name`. Falso si no está o no lo recibió.
    /// `timeoutMs` es el tiempo TOTAL que puede bloquear (conectar, escribir y cerrar).
    static bool sendTo(const QString &name, const Message &message, int timeoutMs = 1500);

    /// \brief Como sendTo() pero sin bloquear: para quien ya tiene ventana (soltar una
    /// pestaña, avisar al origen de un traspaso) y no debe congelarla si la otra
    /// instancia tarda. No informa del resultado; se rinde a los `timeoutMs`.
    static void sendAsync(const QString &name, const Message &message, int timeoutMs = 3000);

    /// \brief Entrega `message` a la última instancia viva del registro, y retira del
    /// registro las que ya no existen (cierres anómalos). Falso si no confirma que lo ha
    /// recibido: el sistema acepta los datos aunque el proceso esté colgado.
    static bool sendToLatest(const Message &message, const QString &registry = registryFile(),
                             int timeoutMs = 1500);

    /// \brief Empieza a escuchar en `name` y se anota la última en `registry`.
    bool listen(const QString &name, const QString &registry = registryFile());
    /// \brief Nombre en el que escucha (vacío si no se pudo).
    QString name() const { return m_name; }
    /// \brief Se da de baja y deja de escuchar, tras recoger lo que ya hubiera llegado (que
    /// sale por messageReceived).
    void stop();

signals:
    /// \brief Otra instancia o ejecución envió un mensaje.
    void messageReceived(const SingleInstance::Message &message);

private:
    class Server;
    struct Shared;
    void receive(const Message &message);

    std::shared_ptr<Shared> m_shared;
    QThread m_thread;
    Server *m_server = nullptr;  // vive en `m_thread`
    QString m_name;
    QString m_registry;
    std::function<QStringList(const QStringList &)> m_openFiles;
};

Q_DECLARE_METATYPE(SingleInstance::Message)
