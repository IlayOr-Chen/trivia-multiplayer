import socket
import time

IP = "127.0.0.1"
PORT = 5732
MAX_SIZE = 4096

LOGIN_CODE = 200
LOGIN_REQ_CODE = 201
SIGNUP_CODE = 100
EXIT = -1

DATA_LENGTH_BYTES = 4
NUM_OF_BITS = 8


def convertToBinary(num, bits):
    result = ''

    for i in range(bits - 1, -1, -1):
        result += str((num >> i) & 1)

    return result


def handleUser(choice):
    username = input("Enter your username: ")
    password = input("Enter your password: ")

    if choice == LOGIN_CODE:
        data = '{"username": "' + username + '", "password": "' + password + '"}'
        code = LOGIN_CODE  # 100
    elif choice == SIGNUP_CODE:
        mail = input("Enter your mail: ")
        data = '{"username": "' + username + '", "password": "' + password + '", "email": "' + mail + '"}'
        code = SIGNUP_CODE  # 200

    packet_length = len(data)

    # serialize the request
    req = convertToBinary(code, NUM_OF_BITS) + convertToBinary(packet_length, DATA_LENGTH_BYTES * NUM_OF_BITS)
    req += ''.join(format(ord(char), '08b') for char in data)

    return req


def binaryToString(binary_data):
    chars = []

    for i in range(0, len(binary_data), 8):
        byte = binary_data[i:i+8]
        chars.append(chr(int(byte, 2)))

    return ''.join(chars)


def main():
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((IP, PORT))

    print(sock.recv(MAX_SIZE).decode())

    choice = 0
    user_logged = False
    while choice != EXIT:
        if not user_logged:
            choice = int(input("Enter 0 for SignUp\n1 for Login\n-1 for Exit\n"))
            if choice == 0:
                choice = SIGNUP_CODE  # 200
            elif choice == 1:
                choice = LOGIN_CODE  # 100
            else:
                break

            # send the request to the server
            request = handleUser(choice)
            sock.send(request.encode())

            # receive the response from the server
            data = sock.recv(MAX_SIZE)

            # deserialize the response from the server
            code = int(data[0:8], 2)
            response_data = binaryToString(data[40:])

            # print the response
            print(response_data)

            if code == LOGIN_REQ_CODE:
                user_logged = True
        else:
            print("The user already logged in")
            break

        time.sleep(1)


if __name__ == '__main__':
    main()


