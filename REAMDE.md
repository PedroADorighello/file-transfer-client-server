# File Transfer Client-Server

Sistema simples de transferência de arquivos entre cliente (Python) e servidor (C++). Permite mover arquivos da pasta `downloads` do cliente para a pasta `uploads` do servidor.

---

## Estrutura do projeto

```
file-transfer-client-server/
│
├── Servidor/
│   ├── Servidor.cpp          # Código do servidor em C++
│   └── uploads/            # Pasta onde os arquivos recebidos são salvos
│
├── Cliente/
│   ├── Cliente.py           # Código do cliente em Python
│   └── downloads/          # Pasta com arquivos a serem enviados
│
└── README.md
```

---

## Requisitos

### Servidor

- C++ compilador (`g++` ou `clang++`)
- Sistema operacional: Linux, macOS ou Windows

### Cliente

- Python 3.x
- Biblioteca padrão `socket`

---

## Como executar

### 1. Rodando o servidor (C++)

1. Compile o servidor:

```bash
g++ Servidor.cpp -o servidor
```

2. Execute o servidor:

```bash
./servidor       # Linux/macOS
servidor.exe     # Windows
```

O servidor ficará ouvindo na porta definida (padrão: 12345) e criará a pasta `uploads` se não existir.

---

### 2. Rodando o cliente (Python)

1. Navegue até a pasta `Cliente` e execute:

```bash
python Cliente.py
```

2. Digite o nome do arquivo que deseja enviar (ex.: `texto.txt`).\
   O cliente enviará automaticamente o conteúdo do arquivo para o servidor.

---

## Observações

- Certifique-se de que o cliente saiba o IP e a porta do servidor.
- Arquivos com o mesmo nome no servidor serão sobrescritos.
- Evite caracteres inválidos no nome do arquivo (`\ / : * ? " < > |`).
- O sistema foi desenvolvido para testes em redes confiáveis e fins educacionais.

---

## Contribuição

Pull requests são bem-vindos! Para grandes mudanças, abra uma issue primeiro para discutir.

---
