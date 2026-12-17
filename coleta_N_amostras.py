import serial
import struct
import csv
import sys
import time
import threading


def enviar_setpoints(ser):

    while ser.is_open:
        try:
            texto = input().strip().replace(',', '.')
            if texto:
                ser.write(f"S{float(texto)}\n".encode('ascii'))
        except ValueError:
            print("Setpoint inválido.")
        except (EOFError, OSError, serial.SerialException):
            break


def iniciar_coleta_N():

    print("Iniciando script de aquisição (N Amostras) com START/END Flags...")
    try:
        port = input("Digite a porta COM (ex: COM3): ")
        baud = 115200

        Fs = float(input("Digite a Frequência de Amostragem (Fs) em Hz (use 240): "))

        N_TOTAL = int(input("Digite o Número Total de Amostras a coletar (ex: 500): "))
        filename = input("Digite o nome do arquivo de saída (ex: degrau.csv): ")
    except ValueError:
        print("Entrada inválida.")
        return


    dt = 1.0 / Fs


    DATA_FORMAT = '<fff'
    DATA_SIZE = struct.calcsize(DATA_FORMAT)  #12 bytes


    START_FLAG = b'\xAA'  # 10101010
    END_FLAG = b'\x55'    # 01010101

    ser = None
    csv_file = None

    print(f"\nIniciando... Coletando {N_TOTAL} amostras.")
    print(f"Procurando START_FLAG ({START_FLAG.hex().upper()})...")

    try:

        ser = serial.Serial(port, baud, timeout=2)
        csv_file = open(filename, 'w', newline='')
        csv_writer = csv.writer(csv_file)

        csv_writer.writerow(['Tempo (s)', 'Temperatura (C)', 'U (%)', 'Setpoint (C)'])

        time.sleep(1)
        ser.reset_input_buffer()


        while True:
            byte_lido = ser.read(1)
            if not byte_lido:
                print("Timeout! Arduino não enviou dados para sincronia inicial.")
                raise serial.SerialTimeoutException()
            if byte_lido == START_FLAG:
                print("Sincronizado (Start Flag encontrado)! Coletando dados...")
                break


        print("Para mudar o setpoint, digite o valor e aperte Enter.")
        threading.Thread(target=enviar_setpoints, args=(ser,), daemon=True).start()


        for i in range(N_TOTAL):
            #dados
            data_bytes = ser.read(DATA_SIZE)
            #fim
            footer_byte = ser.read(1)

            #ve se pegou as amostras
            if len(data_bytes) == DATA_SIZE and len(footer_byte) == 1:

                if footer_byte == END_FLAG:

                    temp_val, u_val, ref_val = struct.unpack(DATA_FORMAT, data_bytes)
                    current_time = i * dt
                    csv_writer.writerow([current_time, temp_val, u_val, ref_val])


                    if i < N_TOTAL - 1:
                        next_header = ser.read(1)
                        if next_header != START_FLAG:
                            print(f"Perda de Sincronia na amostra {i}! "
                                  f"(Esperava AA, veio {next_header.hex()})")

                            while True:
                                possible_start = ser.read(1)
                                if not possible_start:
                                    break
                                if possible_start == START_FLAG:
                                    break
                else:

                    print(f"Erro de Footer na amostra {i}! "
                          f"(Veio {footer_byte.hex()} em vez de 55)")

                    while True:
                        b = ser.read(1)
                        if not b or b == START_FLAG:
                            break
            else:
                print(f"Timeout de leitura na amostra {i}.")
                break

        print(f"\nColeta de {N_TOTAL} amostras concluída.")

    except serial.SerialException as e:
        print(f"\nERRO SERIAL: {e}")
    except serial.SerialTimeoutException:
        print("Timeout de comunicação.")
    except KeyboardInterrupt:
        print("\nColeta interrompida pelo usuário.")
    finally:

        if ser and ser.is_open:
            ser.close()
            print(f"Porta {port} fechada.")
        if csv_file:
            csv_file.close()
            print(f"Arquivo {filename} salvo.")



if __name__ == "__main__":
    iniciar_coleta_N()
