#define WIN32_LEAN_AND_MEAN

#include <winsock2.h>
#include <windows.h>
#include <cstdio>
#include <cstring>

bool receiveFile(SOCKET server, const char* source, HANDLE file)
{
  char name[64]{};
  std::memcpy(name, source, std::strlen(source));

  for (int sent = 0; sent < 63;)
  {
    int count = send(server, name + sent, 63 - sent, 0);
    if (count <= 0)
    {
      return false;
    }
    sent += count;
  }

  LONGLONG left = 0;
  if (recv(server, reinterpret_cast<char*>(&left), sizeof(left), MSG_WAITALL) != sizeof(left) ||
      left < 0)
  {
    return false;
  }

  char buffer[8192];
  while (left > 0)
  {
    int count = left < 8192 ? static_cast<int>(left) : 8192;
    int received = recv(server, buffer, count, 0);
    if (received <= 0)
    {
      return false;
    }

    DWORD written = 0;
    if (!WriteFile(file, buffer, received, &written, nullptr) ||
        written != static_cast<DWORD>(received))
    {
      return false;
    }
    left -= received;
  }

  return true;
}

int main(int argc, char* argv[])
{
  if (argc != 3 || std::strlen(argv[1]) == 0 || std::strlen(argv[1]) > 63)
  {
    std::puts("Usage: client <source (1..63 bytes)> <new copy>");
    return 1;
  }

  WSADATA wsa{};
  if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
  {
    return 1;
  }

  HANDLE file = CreateFileA(argv[2], GENERIC_WRITE, 0, nullptr,
    CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE)
  {
    std::fprintf(stderr, "Cannot create file: %lu\n", GetLastError());
    WSACleanup();
    return 1;
  }

  SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(12345);
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

  bool success = server != INVALID_SOCKET &&
    connect(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0 &&
    receiveFile(server, argv[1], file);

  if (server != INVALID_SOCKET)
  {
    closesocket(server);
  }
  WSACleanup();
  success = CloseHandle(file) && success;

  if (!success)
  {
    DeleteFileA(argv[2]);
  }

  std::puts(success ? "File saved" : "Transfer failed");
  return success ? 0 : 1;
}
