#pragma once

#include <W5500lwIP.h>

namespace Hardware {

// The bundled raw driver assumes an exclusive SPI bus. Restore its settings
// for each raw operation; the GUI separately excludes the async lwIP worker.
class SharedSpiW5500 : public Wiznet5500 {
    SPIClass& spi;
    class Transaction {
        SPIClass& spi;
    public:
        explicit Transaction(SPIClass& bus) : spi(bus) {
            spi.beginTransaction(SPISettings(4000000, MSBFIRST, SPI_MODE0));
        }
        ~Transaction() { spi.endTransaction(); }
    };
public:
    uint32_t receivePolls=0;
    SharedSpiW5500(int8_t cs, SPIClass& bus, int8_t intr)
        : Wiznet5500(cs,bus,intr), spi(bus) {}
    bool begin(const uint8_t* mac, netif* net) {
        Transaction transaction(spi);
        return Wiznet5500::begin(mac,net);
    }
    void end() {
        Transaction transaction(spi);
        Wiznet5500::end();
    }
    uint16_t sendFrame(pbuf* packet) {
        Transaction transaction(spi);
        return Wiznet5500::sendFrame(packet);
    }
    bool isLinked() {
        ethernet_arch_lwip_begin();
        bool result;
        {
            Transaction transaction(spi);
            result=Wiznet5500::isLinked();
        }
        ethernet_arch_lwip_end();
        return result;
    }
protected:
    uint16_t readFrameSize() {
        ++receivePolls;
        Transaction transaction(spi);
        return Wiznet5500::readFrameSize();
    }
    void discardFrame(uint16_t size) {
        Transaction transaction(spi);
        Wiznet5500::discardFrame(size);
    }
    uint16_t readFrameData(uint8_t* data,uint16_t size) {
        Transaction transaction(spi);
        return Wiznet5500::readFrameData(data,size);
    }
};

// Scope on Core 0 excludes background Ethernet access during display work.
// Destruction releases it on every early return from loop().
class EthernetBackgroundGuard {
    bool active;
public:
    explicit EthernetBackgroundGuard(bool enabled) : active(enabled) {
        if(active) ethernet_arch_lwip_begin();
    }
    ~EthernetBackgroundGuard() {
        if(active) ethernet_arch_lwip_end();
    }
};
}
