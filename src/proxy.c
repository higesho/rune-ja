/* wsock32.dll の代理: システムの wsock32.dll（SysWOW64）の全関数を中継する（tools/gen_proxy.py で生成） */
#include <windows.h>

static void *pf_1141;
static void *pf_1111;
static void *pf_1112;
static void *pf_1142;
static void *pf_1109;
static void *pf_1110;
static void *pf_1115;
static void *pf_1116;
static void *pf_1119;
static void *pf_1120;
static void *pf_1113;
static void *pf_1114;
static void *pf_24;
static void *pf_1130;
static void *pf_1117;
static void *pf_1118;
static void *pf_1140;
static void *pf_500;
static void *pf_102;
static void *pf_103;
static void *pf_105;
static void *pf_104;
static void *pf_107;
static void *pf_106;
static void *pf_101;
static void *pf_108;
static void *pf_113;
static void *pf_116;
static void *pf_111;
static void *pf_114;
static void *pf_1107;
static void *pf_109;
static void *pf_112;
static void *pf_115;
static void *pf_110;
static void *pf_1000;
static void *pf_151;
static void *pf_1;
static void *pf_2;
static void *pf_3;
static void *pf_4;
static void *pf_1106;
static void *pf_51;
static void *pf_52;
static void *pf_57;
static void *pf_1101;
static void *pf_5;
static void *pf_53;
static void *pf_54;
static void *pf_55;
static void *pf_56;
static void *pf_6;
static void *pf_7;
static void *pf_8;
static void *pf_9;
static void *pf_10;
static void *pf_1100;
static void *pf_11;
static void *pf_12;
static void *pf_13;
static void *pf_14;
static void *pf_15;
static void *pf_1102;
static void *pf_16;
static void *pf_17;
static void *pf_1103;
static void *pf_1104;
static void *pf_1108;
static void *pf_18;
static void *pf_19;
static void *pf_20;
static void *pf_1105;
static void *pf_21;
static void *pf_22;
static void *pf_23;

void proxy_init(void)
{
    char path[MAX_PATH]; HMODULE m;
    UINT n = GetSystemDirectoryA(path, MAX_PATH);
    lstrcpyA(path + n, "\\wsock32.dll");
    m = LoadLibraryA(path);
    if (!m) return;
    pf_1141 = (void*)GetProcAddress(m, "AcceptEx");
    pf_1111 = (void*)GetProcAddress(m, "EnumProtocolsA");
    pf_1112 = (void*)GetProcAddress(m, "EnumProtocolsW");
    pf_1142 = (void*)GetProcAddress(m, "GetAcceptExSockaddrs");
    pf_1109 = (void*)GetProcAddress(m, "GetAddressByNameA");
    pf_1110 = (void*)GetProcAddress(m, "GetAddressByNameW");
    pf_1115 = (void*)GetProcAddress(m, "GetNameByTypeA");
    pf_1116 = (void*)GetProcAddress(m, "GetNameByTypeW");
    pf_1119 = (void*)GetProcAddress(m, "GetServiceA");
    pf_1120 = (void*)GetProcAddress(m, "GetServiceW");
    pf_1113 = (void*)GetProcAddress(m, "GetTypeByNameA");
    pf_1114 = (void*)GetProcAddress(m, "GetTypeByNameW");
    pf_24 = (void*)GetProcAddress(m, "MigrateWinsockConfiguration");
    pf_1130 = (void*)GetProcAddress(m, "NPLoadNameSpaces");
    pf_1117 = (void*)GetProcAddress(m, "SetServiceA");
    pf_1118 = (void*)GetProcAddress(m, "SetServiceW");
    pf_1140 = (void*)GetProcAddress(m, "TransmitFile");
    pf_500 = (void*)GetProcAddress(m, "WEP");
    pf_102 = (void*)GetProcAddress(m, "WSAAsyncGetHostByAddr");
    pf_103 = (void*)GetProcAddress(m, "WSAAsyncGetHostByName");
    pf_105 = (void*)GetProcAddress(m, "WSAAsyncGetProtoByName");
    pf_104 = (void*)GetProcAddress(m, "WSAAsyncGetProtoByNumber");
    pf_107 = (void*)GetProcAddress(m, "WSAAsyncGetServByName");
    pf_106 = (void*)GetProcAddress(m, "WSAAsyncGetServByPort");
    pf_101 = (void*)GetProcAddress(m, "WSAAsyncSelect");
    pf_108 = (void*)GetProcAddress(m, "WSACancelAsyncRequest");
    pf_113 = (void*)GetProcAddress(m, "WSACancelBlockingCall");
    pf_116 = (void*)GetProcAddress(m, "WSACleanup");
    pf_111 = (void*)GetProcAddress(m, "WSAGetLastError");
    pf_114 = (void*)GetProcAddress(m, "WSAIsBlocking");
    pf_1107 = (void*)GetProcAddress(m, "WSARecvEx");
    pf_109 = (void*)GetProcAddress(m, "WSASetBlockingHook");
    pf_112 = (void*)GetProcAddress(m, "WSASetLastError");
    pf_115 = (void*)GetProcAddress(m, "WSAStartup");
    pf_110 = (void*)GetProcAddress(m, "WSAUnhookBlockingHook");
    pf_1000 = (void*)GetProcAddress(m, "WSApSetPostRoutine");
    pf_151 = (void*)GetProcAddress(m, "__WSAFDIsSet");
    pf_1 = (void*)GetProcAddress(m, "accept");
    pf_2 = (void*)GetProcAddress(m, "bind");
    pf_3 = (void*)GetProcAddress(m, "closesocket");
    pf_4 = (void*)GetProcAddress(m, "connect");
    pf_1106 = (void*)GetProcAddress(m, "dn_expand");
    pf_51 = (void*)GetProcAddress(m, "gethostbyaddr");
    pf_52 = (void*)GetProcAddress(m, "gethostbyname");
    pf_57 = (void*)GetProcAddress(m, "gethostname");
    pf_1101 = (void*)GetProcAddress(m, "getnetbyname");
    pf_5 = (void*)GetProcAddress(m, "getpeername");
    pf_53 = (void*)GetProcAddress(m, "getprotobyname");
    pf_54 = (void*)GetProcAddress(m, "getprotobynumber");
    pf_55 = (void*)GetProcAddress(m, "getservbyname");
    pf_56 = (void*)GetProcAddress(m, "getservbyport");
    pf_6 = (void*)GetProcAddress(m, "getsockname");
    pf_7 = (void*)GetProcAddress(m, "getsockopt");
    pf_8 = (void*)GetProcAddress(m, "htonl");
    pf_9 = (void*)GetProcAddress(m, "htons");
    pf_10 = (void*)GetProcAddress(m, "inet_addr");
    pf_1100 = (void*)GetProcAddress(m, "inet_network");
    pf_11 = (void*)GetProcAddress(m, "inet_ntoa");
    pf_12 = (void*)GetProcAddress(m, "ioctlsocket");
    pf_13 = (void*)GetProcAddress(m, "listen");
    pf_14 = (void*)GetProcAddress(m, "ntohl");
    pf_15 = (void*)GetProcAddress(m, "ntohs");
    pf_1102 = (void*)GetProcAddress(m, "rcmd");
    pf_16 = (void*)GetProcAddress(m, "recv");
    pf_17 = (void*)GetProcAddress(m, "recvfrom");
    pf_1103 = (void*)GetProcAddress(m, "rexec");
    pf_1104 = (void*)GetProcAddress(m, "rresvport");
    pf_1108 = (void*)GetProcAddress(m, "s_perror");
    pf_18 = (void*)GetProcAddress(m, "select");
    pf_19 = (void*)GetProcAddress(m, "send");
    pf_20 = (void*)GetProcAddress(m, "sendto");
    pf_1105 = (void*)GetProcAddress(m, "sethostname");
    pf_21 = (void*)GetProcAddress(m, "setsockopt");
    pf_22 = (void*)GetProcAddress(m, "shutdown");
    pf_23 = (void*)GetProcAddress(m, "socket");
}

__declspec(naked) void p_1141(void) { __asm { jmp dword ptr [pf_1141] } }
__declspec(naked) void p_1111(void) { __asm { jmp dword ptr [pf_1111] } }
__declspec(naked) void p_1112(void) { __asm { jmp dword ptr [pf_1112] } }
__declspec(naked) void p_1142(void) { __asm { jmp dword ptr [pf_1142] } }
__declspec(naked) void p_1109(void) { __asm { jmp dword ptr [pf_1109] } }
__declspec(naked) void p_1110(void) { __asm { jmp dword ptr [pf_1110] } }
__declspec(naked) void p_1115(void) { __asm { jmp dword ptr [pf_1115] } }
__declspec(naked) void p_1116(void) { __asm { jmp dword ptr [pf_1116] } }
__declspec(naked) void p_1119(void) { __asm { jmp dword ptr [pf_1119] } }
__declspec(naked) void p_1120(void) { __asm { jmp dword ptr [pf_1120] } }
__declspec(naked) void p_1113(void) { __asm { jmp dword ptr [pf_1113] } }
__declspec(naked) void p_1114(void) { __asm { jmp dword ptr [pf_1114] } }
__declspec(naked) void p_24(void) { __asm { jmp dword ptr [pf_24] } }
__declspec(naked) void p_1130(void) { __asm { jmp dword ptr [pf_1130] } }
__declspec(naked) void p_1117(void) { __asm { jmp dword ptr [pf_1117] } }
__declspec(naked) void p_1118(void) { __asm { jmp dword ptr [pf_1118] } }
__declspec(naked) void p_1140(void) { __asm { jmp dword ptr [pf_1140] } }
__declspec(naked) void p_500(void) { __asm { jmp dword ptr [pf_500] } }
__declspec(naked) void p_102(void) { __asm { jmp dword ptr [pf_102] } }
__declspec(naked) void p_103(void) { __asm { jmp dword ptr [pf_103] } }
__declspec(naked) void p_105(void) { __asm { jmp dword ptr [pf_105] } }
__declspec(naked) void p_104(void) { __asm { jmp dword ptr [pf_104] } }
__declspec(naked) void p_107(void) { __asm { jmp dword ptr [pf_107] } }
__declspec(naked) void p_106(void) { __asm { jmp dword ptr [pf_106] } }
__declspec(naked) void p_101(void) { __asm { jmp dword ptr [pf_101] } }
__declspec(naked) void p_108(void) { __asm { jmp dword ptr [pf_108] } }
__declspec(naked) void p_113(void) { __asm { jmp dword ptr [pf_113] } }
__declspec(naked) void p_116(void) { __asm { jmp dword ptr [pf_116] } }
__declspec(naked) void p_111(void) { __asm { jmp dword ptr [pf_111] } }
__declspec(naked) void p_114(void) { __asm { jmp dword ptr [pf_114] } }
__declspec(naked) void p_1107(void) { __asm { jmp dword ptr [pf_1107] } }
__declspec(naked) void p_109(void) { __asm { jmp dword ptr [pf_109] } }
__declspec(naked) void p_112(void) { __asm { jmp dword ptr [pf_112] } }
__declspec(naked) void p_115(void) { __asm { jmp dword ptr [pf_115] } }
__declspec(naked) void p_110(void) { __asm { jmp dword ptr [pf_110] } }
__declspec(naked) void p_1000(void) { __asm { jmp dword ptr [pf_1000] } }
__declspec(naked) void p_151(void) { __asm { jmp dword ptr [pf_151] } }
__declspec(naked) void p_1(void) { __asm { jmp dword ptr [pf_1] } }
__declspec(naked) void p_2(void) { __asm { jmp dword ptr [pf_2] } }
__declspec(naked) void p_3(void) { __asm { jmp dword ptr [pf_3] } }
__declspec(naked) void p_4(void) { __asm { jmp dword ptr [pf_4] } }
__declspec(naked) void p_1106(void) { __asm { jmp dword ptr [pf_1106] } }
__declspec(naked) void p_51(void) { __asm { jmp dword ptr [pf_51] } }
__declspec(naked) void p_52(void) { __asm { jmp dword ptr [pf_52] } }
__declspec(naked) void p_57(void) { __asm { jmp dword ptr [pf_57] } }
__declspec(naked) void p_1101(void) { __asm { jmp dword ptr [pf_1101] } }
__declspec(naked) void p_5(void) { __asm { jmp dword ptr [pf_5] } }
__declspec(naked) void p_53(void) { __asm { jmp dword ptr [pf_53] } }
__declspec(naked) void p_54(void) { __asm { jmp dword ptr [pf_54] } }
__declspec(naked) void p_55(void) { __asm { jmp dword ptr [pf_55] } }
__declspec(naked) void p_56(void) { __asm { jmp dword ptr [pf_56] } }
__declspec(naked) void p_6(void) { __asm { jmp dword ptr [pf_6] } }
__declspec(naked) void p_7(void) { __asm { jmp dword ptr [pf_7] } }
__declspec(naked) void p_8(void) { __asm { jmp dword ptr [pf_8] } }
__declspec(naked) void p_9(void) { __asm { jmp dword ptr [pf_9] } }
__declspec(naked) void p_10(void) { __asm { jmp dword ptr [pf_10] } }
__declspec(naked) void p_1100(void) { __asm { jmp dword ptr [pf_1100] } }
__declspec(naked) void p_11(void) { __asm { jmp dword ptr [pf_11] } }
__declspec(naked) void p_12(void) { __asm { jmp dword ptr [pf_12] } }
__declspec(naked) void p_13(void) { __asm { jmp dword ptr [pf_13] } }
__declspec(naked) void p_14(void) { __asm { jmp dword ptr [pf_14] } }
__declspec(naked) void p_15(void) { __asm { jmp dword ptr [pf_15] } }
__declspec(naked) void p_1102(void) { __asm { jmp dword ptr [pf_1102] } }
__declspec(naked) void p_16(void) { __asm { jmp dword ptr [pf_16] } }
__declspec(naked) void p_17(void) { __asm { jmp dword ptr [pf_17] } }
__declspec(naked) void p_1103(void) { __asm { jmp dword ptr [pf_1103] } }
__declspec(naked) void p_1104(void) { __asm { jmp dword ptr [pf_1104] } }
__declspec(naked) void p_1108(void) { __asm { jmp dword ptr [pf_1108] } }
__declspec(naked) void p_18(void) { __asm { jmp dword ptr [pf_18] } }
__declspec(naked) void p_19(void) { __asm { jmp dword ptr [pf_19] } }
__declspec(naked) void p_20(void) { __asm { jmp dword ptr [pf_20] } }
__declspec(naked) void p_1105(void) { __asm { jmp dword ptr [pf_1105] } }
__declspec(naked) void p_21(void) { __asm { jmp dword ptr [pf_21] } }
__declspec(naked) void p_22(void) { __asm { jmp dword ptr [pf_22] } }
__declspec(naked) void p_23(void) { __asm { jmp dword ptr [pf_23] } }
