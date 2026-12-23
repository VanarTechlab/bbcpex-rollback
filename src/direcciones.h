// CPEX Rollback: rollback para BlazBlue Chronophantasma Extend (Steam). GPL-3.0, ver LICENSE.
// Direcciones de BBCPEX.exe (fecha interna 1460031962, base fija 0x400000). "Site" es la llamada que se engancha y "Fn" la
// funcion original.
#pragma once

static const u32 kStamp = 1460031962;  // fecha interna del ejecutable: si no coincide, el mod no instala nada
static const u32 kVtBattle = 0x7D2B3C;  // tabla de funciones de la escena de pelea
static const u32 kVtPause = 0x7F724C;  // tabla de funciones del menu de pausa
static const u32 kExpMain = 0x4C46E0, kExpRound = 0x4C0080, kExpPause = 0x5C0880;  // funciones esperadas en esas tablas (comprobacion)
static const u32 kUpdate = 0x4C41D0;  // avanza la pelea un frame
static const u32 kMgrGet = 0x4B7170;  // devuelve el gestor de la pelea
static const u32 kMgr = 0xC47BA8, kMgrSize = 0x838B8;  // gestor de la pelea: personajes, tiempo, fase
static const u32 kCam = 0xCCB4A8, kCamSize = 0x14C;  // camara
static const u32 kEtc = 0xCCF740, kEtcSize = 0x3D2870;  // datos sueltos de la pelea
static const u32 kFxGet = 0x4052C0;  // efectos
static const u32 kPollSite = 0x4713D0, kPollFn = 0x470EB0;  // lectura de cada mando
static const u32 kPauseSite = 0x4C438B, kPauseFn = 0x497FA0;  // consulta de si la pelea esta en pausa
static const u32 kStageSite = 0x4C43F0, kStageFn = 0x4AE630;  // escenario
static const u32 kClock = 0x868D24;  // posicion de escritura de las ordenes de dibujo
static const u32 kWordSite = 0x4B2CA7, kWordFn = 0x4AF780;  // dato de control por jugador (direccion y botones)
static const u32 kFx3Get = 0x45ED00, kFx3Free = 0x45E880;  // efectos 3D
static const u32 kCamList = 0x403650, kCamFind = 0x403630;  // lista de camaras
static const u32 kSoundVt = 0x7C4FE4;  // tabla de funciones del sonido (XACT)
static const u32 kDrawSite = 0x4C4420, kDrawFn = 0x470200;  // dibujo de la pelea
static const u32 kFade = 0xAB2240;  // fundidos de pantalla
static const u32 kEndSite = 0x4C446E, kEndFn = 0x4B85B0;  // cierre de la pelea (menu final)
static const u32 kDurSite = 0x51A976, kDurFn = 0x493DC0;  // duracion de las voces
static const u32 kScript = 0x4D4870;  // interprete de los guiones de personajes
static const u32 kWaitSite = 0x5C2112, kWaitFn = 0x479C80;  // espera de la red del juego
static const u32 kSendSite = 0x5C24D8, kSendFn = 0x4763E0;  // envio del control propio
static const u32 kFetchSite = 0x5C24F5, kFetchFn = 0x472CC0;  // lectura del control del rival
static const u32 kIdxSite = 0x4B2D0E, kIdxFn = 0x5C2D60;  // contador de frames de la grabacion
static const u32 kRoundSite = 0x4B755A, kRoundFn = 0x5C2780;  // comienzo de round
static const u32 kCtl0 = 1;
static const bool kRealGame = true;
static void PrepareAddresses() {}  // el simulador de pruebas las calcula aqui; en el juego son fijas
