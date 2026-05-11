#include <iostream>
#include <string>
#include <vector>
using namespace std;

#define RAYGUI_IMPLEMENTATION
#include "raygui.h" 
#include "raylib.h"




// --- LOGIKA DATA (SESUAI KODE ASLI FEBY) ---

struct Pasien {
    int id;
    string nama;
    int urgensi; // 10, 100, 200
    int kelas;   // 1, 2, 3
    int skorTotal;
};

// 1. BST untuk Arsip
struct NodeBST {
    int key;
    Pasien data;
    NodeBST *left, *right;
    NodeBST(Pasien p) {
        key = p.id;
        data = p;
        left = right = NULL;
    }
};

NodeBST* insertArsip(NodeBST* node, Pasien p) {
    if (node == NULL) return new NodeBST(p);
    if (p.id < node->key) node->left = insertArsip(node->left, p);
    else if (p.id > node->key) node->right = insertArsip(node->right, p);
    return node;
}

NodeBST* searchArsip(NodeBST* root, int targetID) {
    if (root == NULL || root->key == targetID) return root;
    if (root->key < targetID) return searchArsip(root->left, targetID);
    return searchArsip(root->right, targetID);
}

// 2. Stack untuk Activity Log
struct NodeStack {
    string info;
    NodeStack* next;
};

class ActivityStack {
public:
    NodeStack* top = NULL;
    void push(string pesan) {
        NodeStack* n = new NodeStack{pesan, top};
        top = n;
    }
};

// 3. Priority Queue IGD
class TriasePriority {
public:
    Pasien data[10];
    int size = 0;
    void enqueue(Pasien p) {
        if (size >= 10) return;
        p.skorTotal = p.urgensi + p.kelas;
        int i = size - 1;
        while (i >= 0 && data[i].skorTotal > p.skorTotal) {
            data[i + 1] = data[i];
            i--;
        }
        data[i + 1] = p;
        size++;
    }
    Pasien dequeue() {
        Pasien p = data[0];
        for (int i = 0; i < size - 1; i++) data[i] = data[i + 1];
        size--;
        return p;
    }
};

// 4. Circular Queue Kamar
class KamarCircular {
public:
    int kamar[5];
    bool status[5];
    Pasien detail[5];
    int front = 0, count = 0, MAX = 5;
    KamarCircular() {
        for(int i=0; i<5; i++) {
            kamar[i] = 101 + i;
            status[i] = false;
        }
    }
    int alokasiKamar(Pasien p) {
        if (count == MAX) return -1;
        // Mencari kamar kosong berdasarkan urutan sirkular
        int idx = (front + count) % MAX;
        status[idx] = true;
        detail[idx] = p;
        count++;
        return kamar[idx];
    }
    Pasien checkout(int idNo) {
        for(int i=0; i<MAX; i++) {
            if(kamar[i] == idNo && status[i]) {
                status[i] = false;
                count--;
                // Geser front ke indeks setelah yang baru keluar untuk efisiensi sirkular
                front = (i + 1) % MAX;
                return detail[i];
            }
        }
        return {0, "", 0, 0, 0};
    }
};

// 5. Deque untuk Transit
struct NodeDeque {
    Pasien p;
    NodeDeque *next, *prev;
};

class TransitDeque {
public:
    NodeDeque *head = NULL, *tail = NULL;
    void insertRear(Pasien p) {
        NodeDeque* n = new NodeDeque{p, NULL, tail};
        if (!tail) head = tail = n;
        else { tail->next = n; tail = n; }
    }
    void insertFront(Pasien p) {
        NodeDeque* n = new NodeDeque{p, head, NULL};
        if (!head) head = tail = n;
        else { head->prev = n; head = n; }
    }
    Pasien removeFront() {
        if (!head) return {0, "", 0, 0, 0};
        NodeDeque* t = head; Pasien p = t->p;
        head = head->next;
        if (!head) tail = NULL; else head->prev = NULL;
        delete t;
        return p;
    }
};

// --- GUI STATE & CONFIG ---
enum AppState { DASHBOARD, MODAL_REGIS, MODAL_EMERGENCY, MODAL_SEARCH, MODAL_CHECKOUT };

int main() {
    InitWindow(1280, 800, "HoRMS SMART HOSPITAL - FEBY VALENTINE");
    SetTargetFPS(60);

    // Initializations
    TriasePriority igd;
    KamarCircular kamar;
    TransitDeque transit;
    ActivityStack log;
    NodeBST* rootArsip = NULL;
    AppState currentState = DASHBOARD;

    // Input States
    char inputNama[32] = "\0";
    int letterCount = 0;
    int inputKondisi = 1; // 1:Kritis, 2:Sedang, 3:Ringan
    int inputKelas = 1;
    int autoID = 1;
    string searchResult = "Belum mencari ID...";

    log.push("Sistem HoRMS Online.");

    while (!WindowShouldClose()) {
        // --- LOGIKA UPDATE ---
        
        // Input Handling for Modal
        if (currentState != DASHBOARD) {
            int key = GetCharPressed();
            while (key > 0) {
                if ((key >= 32) && (key <= 125) && (letterCount < 31)) {
                    inputNama[letterCount] = (char)key;
                    inputNama[letterCount+1] = '\0';
                    letterCount++;
                }
                key = GetCharPressed();
            }
            if (IsKeyPressed(KEY_BACKSPACE)) {
                if (letterCount > 0) letterCount--;
                inputNama[letterCount] = '\0';
            }
        }

        // --- DRAWING ---
        BeginDrawing();
        ClearBackground(GetColor(0xFDFDFDFF)); // Warm White Clean

        // 1. Panel Kamar (Top)
        DrawRectangle(30, 30, 1220, 160, WHITE);
        DrawRectangleLinesEx({30, 30, 1220, 160}, 1, GetColor(0xE0E0E0FF));
        DrawText("STATUS KAMAR (Circular Queue)", 50, 45, 18, DARKBLUE);
        DrawText(TextFormat("DEBUG: Front At: %d | Terisi: %d/5", kamar.front, kamar.count), 1000, 45, 14, GRAY);
        
        for(int i=0; i<5; i++) {
            Color roomColor = kamar.status[i] ? GetColor(0xFF8A8AFF) : GetColor(0x8AFFADFF);
            DrawRectangleRounded({50.0f + (i * 240), 80.0f, 220.0f, 90.0f}, 0.2, 8, roomColor);
            DrawText(TextFormat("Kamar %d", kamar.kamar[i]), 65 + (i * 240), 95, 16, BLACK);
            DrawText(kamar.status[i] ? "ISI" : "KOSONG", 65 + (i * 240), 120, 20, DARKGRAY);
            if(kamar.status[i]) DrawText(kamar.detail[i].nama.c_str(), 65 + (i * 240), 145, 14, BLACK);
        }

        // 2. Transit Deque (Middle)
        DrawRectangle(30, 210, 1220, 100, GetColor(0xF5F5F5FF));
        DrawText("TRANSIT AREA (Deque)", 50, 225, 16, DARKGRAY);
        DrawText("FRONT", 50, 255, 14, GRAY);
        DrawText("REAR", 1200, 255, 14, GRAY);
        
        NodeDeque* currT = transit.head;
        int tIdx = 0;
        while(currT) {
            DrawRectangleRounded({120.0f + (tIdx * 160), 245.0f, 140.0f, 40.0f}, 0.5, 8, PURPLE);
            DrawText(currT->p.nama.c_str(), 135 + (tIdx * 160), 258, 14, WHITE);
            currT = currT->next; tIdx++;
        }

        // 3. IGD & Log (Bottom)
        // IGD List
        DrawText("ANTREAN IGD (Priority Queue)", 30, 330, 18, DARKBLUE);
        DrawRectangle(30, 360, 600, 350, WHITE);
        DrawRectangleLinesEx({30, 360, 600, 350}, 1, LIGHTGRAY);
        DrawText("ID    Nama        Urgensi    Kelas    Skor", 50, 375, 15, GRAY);
        for(int i=0; i<igd.size; i++) {
            string uStr = (igd.data[i].urgensi == 10) ? "KRITIS" : (igd.data[i].urgensi == 100 ? "SEDANG" : "RINGAN");
            DrawText(TextFormat("%d     %s", igd.data[i].id, igd.data[i].nama.c_str()), 50, 410 + (i*30), 16, BLACK);
            DrawText(TextFormat("%s        %d        (%d)", uStr.c_str(), igd.data[i].kelas, igd.data[i].skorTotal), 240, 410 + (i*30), 16, BLACK);
        }

        // Activity Log
        DrawText("RIWAYAT AKTIVITAS (Stack)", 650, 330, 18, DARKBLUE);
        DrawRectangle(650, 360, 600, 350, GetColor(0x2C3E50FF));
        NodeStack* currS = log.top;
        int sIdx = 0;
        while(currS && sIdx < 8) {
            DrawText(TextFormat("- %s", currS->info.c_str()), 670, 380 + (sIdx*35), 16, GetColor(0xECF0F1FF));
            currS = currS->next; sIdx++;
        }

        // 4. Action Buttons (Menu)
        DrawRectangle(0, 730, 1280, 70, WHITE);
        DrawLine(0, 730, 1280, 730, LIGHTGRAY);
        
        // Buttons Logic
        if (GuiButton({30, 745, 230, 40}, "1. REGISTRASI (IGD)")) currentState = MODAL_REGIS;
        
        if (GuiButton({280, 745, 230, 40}, "2. PROSES KE KAMAR")) {
            if (!transit.head && igd.size == 0) {
                log.push("Gagal: Antrean kosong!");
            } else if (kamar.count < 5) {
                if (transit.head) {
                    Pasien p = transit.removeFront();
                    int no = kamar.alokasiKamar(p);
                    log.push("Kamar: " + p.nama + " (Transit) masuk " + to_string(no));
                } else {
                    Pasien p = igd.dequeue();
                    int no = kamar.alokasiKamar(p);
                    log.push("Kamar: " + p.nama + " (IGD) masuk " + to_string(no));
                }
            } else if (igd.size > 0) {
                Pasien p = igd.dequeue();
                transit.insertRear(p);
                log.push("Transit: Kamar penuh, " + p.nama + " masuk Transit.");
            }
        }

        if (GuiButton({530, 745, 230, 40}, "3. EMERGENCY BYPASS")) currentState = MODAL_EMERGENCY;
        if (GuiButton({780, 745, 230, 40}, "4. CHECKOUT (PULANG)")) currentState = MODAL_CHECKOUT;
        if (GuiButton({1030, 745, 220, 40}, "5. CARI ARSIP (BST)")) currentState = MODAL_SEARCH;

        // --- MODAL LAYER ---
        if (currentState != DASHBOARD) {
            DrawRectangle(0, 0, 1280, 800, Fade(BLACK, 0.4f));
            DrawRectangleRounded({440, 200, 400, 400}, 0.1, 8, WHITE);
            
            if (currentState == MODAL_REGIS || currentState == MODAL_EMERGENCY) {
                DrawText(currentState == MODAL_REGIS ? "REGISTRASI PASIEN" : "EMERGENCY BYPASS", 470, 230, 20, DARKBLUE);
                DrawText("Nama Pasien:", 470, 280, 16, GRAY);
                DrawRectangleLines(470, 305, 340, 40, LIGHTGRAY);
                DrawText(inputNama, 480, 315, 18, BLACK);

                if (currentState == MODAL_REGIS) {
                    DrawText("Kondisi (1:Kritis, 2:Sedang, 3:Ringan):", 470, 365, 14, GRAY);
                    if (GuiButton({470, 390, 100, 30}, "Kritis")) inputKondisi = 10;
                    if (GuiButton({585, 390, 100, 30}, "Sedang")) inputKondisi = 100;
                    if (GuiButton({700, 390, 100, 30}, "Ringan")) inputKondisi = 200;
                    
                    DrawText("Kelas (1, 2, 3):", 470, 440, 14, GRAY);
                    if (GuiButton({470, 465, 100, 30}, "Kelas 1")) inputKelas = 1;
                    if (GuiButton({585, 465, 100, 30}, "Kelas 2")) inputKelas = 2;
                    if (GuiButton({700, 465, 100, 30}, "Kelas 3")) inputKelas = 3;
                } else {
                    DrawText("Status: EMERGENCY (Prioritas Tertinggi)", 470, 380, 15, MAROON);
                }

                if (GuiButton({470, 530, 340, 40}, "SIMPAN & PROSES")) {
                    Pasien p;
                    p.id = autoID++;
                    p.nama = string(inputNama);
                    if (currentState == MODAL_REGIS) {
                        p.urgensi = inputKondisi;
                        p.kelas = inputKelas;
                        igd.enqueue(p);
                        log.push("Registrasi: " + p.nama + " masuk IGD.");
                    } else {
                        p.urgensi = 10; p.kelas = 1; // Max Priority
                        transit.insertFront(p);
                        log.push("EMERGENCY: " + p.nama + " Bypass Antrean.");
                    }
                    letterCount = 0; inputNama[0] = '\0';
                    currentState = DASHBOARD;
                }
            }
            
            else if (currentState == MODAL_CHECKOUT) {
                DrawText("CHECKOUT KAMAR (101-105)", 470, 230, 20, DARKBLUE);
                for(int i=0; i<5; i++) {
                    if (GuiButton({470.0f, 270.0f + (i*50), 340.0f, 40.0f}, TextFormat("Kamar %d", 101+i))) {
                        Pasien pOut = kamar.checkout(101+i);
                        if (pOut.id != 0) {
                            rootArsip = insertArsip(rootArsip, pOut);
                            log.push("Checkout: " + pOut.nama + " diarsipkan.");
                        }
                        currentState = DASHBOARD;
                    }
                }
            }

            else if (currentState == MODAL_SEARCH) {
                DrawText("CARI ARSIP (ID)", 470, 230, 20, DARKBLUE);
                DrawText("Ketik ID lalu ENTER", 470, 270, 16, GRAY);
                DrawRectangleLines(470, 300, 340, 40, LIGHTGRAY);
                DrawText(inputNama, 480, 310, 18, BLACK); // Reuse inputNama string
                
                if (IsKeyPressed(KEY_ENTER)) {
                    int tid = stoi(string(inputNama));
                    NodeBST* res = searchArsip(rootArsip, tid);
                    if (res) searchResult = "Ditemukan: " + res->data.nama + " (ID:" + to_string(res->key) + ")";
                    else searchResult = "Data ID " + to_string(tid) + " Tidak Ditemukan.";
                    letterCount = 0; inputNama[0] = '\0';
                }
                DrawText(searchResult.c_str(), 470, 360, 16, MAROON);
                if (GuiButton({470, 530, 340, 40}, "KEMBALI")) { currentState = DASHBOARD; searchResult = "..."; }
            }
            
            if (IsKeyPressed(KEY_ESCAPE)) currentState = DASHBOARD;
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}