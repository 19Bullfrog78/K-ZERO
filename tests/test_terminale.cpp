// K-Zero - prove dei comandi lanciati da un terminale (K-048, punto 0a): un terminale finto (pty), la password, e quello che il programma scrive prima di leggere le righe.
// Il pacchetto e' la cassaforte congelata del K-010; la password e' sbagliata apposta: l'esempio delle righe viene prima di aprire la cassaforte, e non si scrive niente.
#include <gtest/gtest.h>

#include <fcntl.h>
#include <poll.h>
#include <sys/wait.h>
#include <unistd.h>

#include <csignal>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

// Tutto quello che il programma scrive sul terminale. Dopo la password si aspetta che taccia, poi una riga vuota: fine dei valori.
std::string dal_terminale(const std::vector<std::string>& argomenti) {
    const int capo = ::posix_openpt(O_RDWR | O_NOCTTY);
    if (capo < 0 || ::grantpt(capo) != 0 || ::unlockpt(capo) != 0) return "nessun terminale";
    const std::string nome = ::ptsname(capo);
    const pid_t figlio = ::fork();
    if (figlio == 0) {
        ::setsid();
        const int t = ::open(nome.c_str(), O_RDWR);
        for (int k = 0; k < 3; ++k) ::dup2(t, k);
        if (t > 2) ::close(t);
        ::close(capo);
        std::vector<char*> a;
        std::string programma = KZERO_ESEGUIBILE;
        a.push_back(programma.data());
        std::vector<std::string> v = argomenti;
        for (std::string& x : v) a.push_back(x.data());
        a.push_back(nullptr);
        ::execv(programma.c_str(), a.data());
        ::_exit(127);
    }
    const auto scrivi = [&](const std::string& t) { return ::write(capo, t.data(), t.size()) == static_cast<ssize_t>(t.size()); };
    std::string out;
    bool vuota = !scrivi("una password sbagliata apposta\n");
    for (int giri = 0; giri < 600; ++giri) {   // al massimo un minuto: la cassaforte ha bisogno di qualche secondo, con il sanitizer di piu'
        pollfd p{capo, POLLIN, 0};
        const int n = ::poll(&p, 1, 100);
        if (n > 0) {
            char b[4096];
            const ssize_t k = ::read(capo, b, sizeof b);
            if (k <= 0) break;   // il programma e' finito
            out.append(b, static_cast<std::size_t>(k));
            if (!vuota && out.find("una riga vuota per finire") != std::string::npos) vuota = scrivi("\n");
        } else if (!vuota && giri > 20) {
            vuota = scrivi("\n");   // nessun esempio: si finisce lo stesso
        }
    }
    int stato = 0;
    if (::waitpid(figlio, &stato, WNOHANG) == 0) {
        ::kill(figlio, SIGKILL);
        ::waitpid(figlio, &stato, 0);
    }
    ::close(capo);
    return out;
}
std::vector<std::string> comando(std::vector<std::string> v) {
    v.insert(v.begin() + 1, std::string(KZERO_CARTELLA_PROVE) + "/esempi/k010-cassaforte");
    for (const char* x : {"--riferimento", "prova", "--data", "2026-10-01", "--utente", "TITOLARE", "--password-da-ingresso"}) v.push_back(x);
    return v;
}

}  // namespace

// Sabotaggio: KZERO_ISATTY non definito in comando_turni.cpp (com'era fino al K-047).
TEST(Terminale, IComandiDeiTurniMostranoLEsempioDelleRighe) {
    for (const std::vector<std::string>& c : {comando({"nuovo-turno", "--turno", "T-X", "--azienda", "ALFA", "--ruolo", "autista"}), comando({"cambia-turno", "--turno", "T-PRIMO", "--dal", "2026-10-05"}),
                                              comando({"correggi-turno", "--turno", "T-PRIMO"})}) {
        const std::string t = dal_terminale(c);
        EXPECT_NE(t.find("Scrivi i valori, una riga per valore"), std::string::npos) << c[0] << ":\n" << t;
        EXPECT_NE(t.find("mezzo: ALFA-05"), std::string::npos) << c[0];
    }
}
// Gli altri comandi lo facevano gia': la prova vede davvero la differenza. Un comando che non legge righe non lo mostra.
TEST(Terminale, IComandiDelleLineeAnche) {
    EXPECT_NE(dal_terminale(comando({"correggi-linea", "--linea", "LN-000001"})).find("Scrivi i valori, una riga per valore"), std::string::npos);
    EXPECT_EQ(dal_terminale(comando({"togli-turno", "--turno", "T-PRIMO"})).find("Scrivi i valori"), std::string::npos);
}
