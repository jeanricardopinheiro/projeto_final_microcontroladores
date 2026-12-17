import serial
import struct
import threading
import time


PORT = "COM5"
BAUD = 115200

START_FLAG = b'\xAA'
END_FLAG = b'\x55'

DATA_FORMAT = '<fff'
DATA_SIZE = struct.calcsize(DATA_FORMAT)

INTERVALO = 1.0

REF_MIN = 0.0
REF_MAX = 40.0


trava_escrita = threading.Lock()


def ler_pacote(ser):

    while True:
        byte = ser.read(1)

        if not byte:
            return None

        if byte == START_FLAG:
            break

    dados = ser.read(DATA_SIZE)

    if len(dados) != DATA_SIZE:
        return None

    footer = ser.read(1)

    if footer != END_FLAG:
        return None

    return struct.unpack(DATA_FORMAT, dados)


def enviar_setpoints(ser):

    while ser.is_open:
        try:
            texto = input().strip().replace(',', '.')

            if not texto:
                continue

            valor = float(texto)

            if valor < REF_MIN or valor > REF_MAX:
                print(f"Setpoint fora da faixa ({REF_MIN:.0f} a {REF_MAX:.0f} °C). "
                      f"O valor será limitado.", flush=True)

            with trava_escrita:
                ser.write(f"S{valor}\n".encode('ascii'))

            print(f">> Setpoint enviado: {valor:.2f} °C", flush=True)

        except ValueError:
            print("Setpoint inválido. Digite apenas o número (ex.: 45).", flush=True)

        except (EOFError, OSError, serial.SerialException):
            break


def main():

    print("=" * 65)
    print("              MONITOR SERIAL - TEMPO REAL")
    print("=" * 65)

    try:

        with serial.Serial(PORT, BAUD, timeout=0.1) as ser:

            print(f"\nConectado em {PORT} - {BAUD} baud")

            time.sleep(2)  # a placa reinicia ao abrir a porta
            ser.reset_input_buffer()

            print("\nAguardando dados...")
            print("Para mudar o setpoint, digite o valor e aperte Enter.\n")

            threading.Thread(target=enviar_setpoints, args=(ser,), daemon=True).start()

            print(
                f"{'TEMPO (s)':>12}"
                f"{'TEMP (°C)':>14}"
                f"{'U (%)':>12}"
                f"{'SETPOINT (°C)':>18}"
            )

            print("-" * 60)

            inicio = time.perf_counter()
            proxima_atualizacao = inicio + INTERVALO

            ultimo_pacote = None

            while True:

                pacote = ler_pacote(ser)

                if pacote is not None:
                    ultimo_pacote = pacote

                agora = time.perf_counter()

                if agora >= proxima_atualizacao:

                    if ultimo_pacote is not None:

                        temperatura, u, setpoint = ultimo_pacote
                        tempo = agora - inicio

                        print(
                            f"{tempo:12.3f}"
                            f"{temperatura:14.3f}"
                            f"{u:12.3f}"
                            f"{setpoint:18.3f}",
                            flush=True
                        )

                    else:
                        print("Aguardando pacote válido...")

                    proxima_atualizacao += INTERVALO

    except serial.SerialException as erro:
        print(f"\nErro serial: {erro}")

    except KeyboardInterrupt:
        print("\n\nMonitoramento encerrado.")


if __name__ == "__main__":
    main()
