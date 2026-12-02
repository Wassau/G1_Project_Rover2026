#include <QCoreApplication>
#include <QDebug>
#include <QEventLoop>
#include <QTimer>
#include <QSerialPortInfo>
#include "motorcontroller.h"
#include "motornanotec.h"

// Espera ms milisegundos SIN bloquear el bucle de eventos de Qt
// (necesario para que readyRead y las señales/slots se procesen).
static void wait(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    const QString PORT   = "COM4";   // el puerto USB que aparece en tu lista
    const float   SPEED  = 300.0f;   // mm/s (sube a 300 cuando todo vaya bien)

    qInfo() << "=== PRUEBA DE 1 MOTOR ===";
    for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts())
        qInfo() << " ->" << info.portName() << "|" << info.description();

    MotorController controller;
    if (!controller.Init(PORT, 9600)) {
        qInfo() << "ERROR: no se pudo abrir" << PORT;
        return 1;
    }

    MotorNanotec motor;
    motor.Initialize(56.0f, 20.0f, 1, &controller);

    // 1. Activar driver y comprobar conexion
    qInfo() << "Activando driver...";
    motor.EnableDriver();
    wait(200);

    qInfo() << "Comprobando conexion...";
    motor.RequestSpeedUpdate();
    wait(300);

    qDebug() << "Respuesta del motor:" << motor.GetLastReply().toHex(' ');

    qInfo() << "  Conectado:" << (motor.EstaConectado() ? "SI" : "NO");

    // 2. Adelante
    qInfo() << "Adelante a" << SPEED << "mm/s";
    motor.SetSpeed(SPEED);
    for (int i = 0; i < 6; i++) {
        wait(500);
        motor.RequestSpeedUpdate();
        wait(200);
         qDebug() << "Respuesta del motor:" << motor.GetLastReply().toHex(' ');
        // tiempo para que llegue la respuesta
        qInfo() << "  Velocidad real:" << motor.GetCurrentSpeed() << "mm/s"
                << "| conectado:" << motor.EstaConectado();
    }

    // 3. Parar (esperamos para que la orden salga por el puerto)
    qInfo() << "Parando...";
    motor.Stop();
    wait(500);

    // 4. Atras
    qInfo() << "Atras a" << SPEED << "mm/s";
    motor.SetSpeed(-SPEED);
    wait(2000);
    motor.RequestSpeedUpdate();
    wait(200);
    qInfo() << "  Velocidad real:" << motor.GetCurrentSpeed() << "mm/s";

    // 5. Parar y salir (la espera final asegura que el MST se envia)
    motor.Stop();
    wait(500);

    qInfo() << "  respuesta al Stop:" << motor.GetLastReply().toHex(' ');

    for (int i = 0; i < 3; i++) {
        wait(500);
        motor.RequestSpeedUpdate();              // preguntamos la velocidad real
        wait(200);
        qInfo() <<"velocidad real:"
                << motor.GetCurrentSpeed() << "mm/s";
    }


    qInfo() << "=== FIN DE LA PRUEBA ===";
    return 0;
}