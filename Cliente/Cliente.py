import socket
import os
import struct
import sys

SERVER_IP = "127.0.0.1"
SERVER_PORT = 13000    
CHUNK_SIZE = 4096        
TIMEOUT = 10          

def enviarArquivo(sock):
    file_path = input("Digite o caminho do arquivo para enviar: ")

    if not os.path.exists(file_path):
        print("Erro: Arquivo não encontrado.")
        return

    try:
        sock.sendall("ENVIAR".encode())
        
        ack = sock.recv(1024).decode()
        if ack != "READY":
            print("Erro: Servidor não está pronto para receber o arquivo.")
            return

        file_name = os.path.basename(file_path)
        file_size = os.path.getsize(file_path)
        sock.sendall(file_name.encode())
        
        ack = sock.recv(1024).decode()
        if ack != "FILENAME_RECEIVED":
            print("Erro: Problema ao enviar o nome do arquivo.")
            return

        sock.sendall(struct.pack("!Q", file_size))

        print(f"Enviando arquivo '{file_name}' ({file_size} bytes)...")

        with open(file_path, "rb") as f:
            while (chunk := f.read(CHUNK_SIZE)):
                sock.sendall(chunk)

        response = sock.recv(1024).decode()
        print("Servidor:", response)

    except Exception as e:
        print(f"Erro ao enviar o arquivo: {e}")

def receberArquivo(sock):
    sock.sendall(b"RECEBER")

    response = sock.recv(1024).decode()
    if response != "READY":
        print("Erro: " + response)
        return

    file_name = input("Digite o nome do arquivo para receber: ")
    sock.sendall(file_name.encode())

    ack = sock.recv(1024).decode()
    if ack != "FILENAME_RECEIVED":
        print("Erro: " + ack)
        return

    response = sock.recv(1024).decode()
    if response.strip() != "OK":
        print("Erro: " + response)
        return

    size_data = sock.recv(8)
    file_size = struct.unpack("!Q", size_data)
    print(f"Recebendo arquivo: {file_name} de tamanho: {file_size[0]} bytes")

    os.makedirs("downloads", exist_ok = True)
    file_path = os.path.join("downloads", file_name)

    with open(file_path, "wb") as f:
        total_received = 0
        while total_received < file_size[0]:
            data = sock.recv(CHUNK_SIZE)
            if not data:
                break
            f.write(data)
            total_received += len(data)

    print(f"Arquivo {file_name} recebido com sucesso!")

def finalizar_conexao(sock):
    sock.sendall(b"EXIT")
    print("Conexão encerrada.")

def main():
    option = ""
    while option != "0":
        option = input("Escolha uma opção:\n1. Enviar arquivo\n2. Receber arquivo\n0. Sair\n> ")

        if option in ["1", "2"]:
            with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as sock:
                try:
                    sock.settimeout(TIMEOUT)
                    sock.connect((SERVER_IP, SERVER_PORT))
                    print("Conectado ao servidor.")

                    if option == "1":
                        enviarArquivo(sock)
                    elif option == "2":
                        receberArquivo(sock)

                except socket.timeout:
                    print("Erro: Tempo limite de conexão atingido.")
                except Exception as e:
                    print(f"Erro durante a operação: {e}")

        elif option == "0":
            with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as sock:
                try:
                    sock.settimeout(TIMEOUT)
                    sock.connect((SERVER_IP, SERVER_PORT))
                    finalizar_conexao(sock)
                except Exception as e:
                    print(f"Erro ao finalizar a conexão: {e}")

        else:
            print("Opção inválida.")

if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\nPrograma encerrado pelo usuário.")
        sys.exit(0)
