#include <gtest/gtest.h>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

// Include the mocks first so they override subsequent includes.
#include "../CommonMocks/Bus.h"
#include "../CommonMocks/Dma.h"
#include "../CommonMocks/Memory.h"
#include "../CommonMocks/Timer.h"

#include "../TestLogger.h"
#include "../../Cpu.h"
#include "../../Interrupt.h"
#include "TestOpcodes.h"


namespace Nes
{


const QString JSON_PATH = "./test_data/65x02/nes6502/v1/";

class CpuEx : public Cpu
{
public:
    CpuEx(Bus *bus, Dma *dma, Interrupt *interrupt, Timer *timer) : Cpu(bus, dma, interrupt, timer) {}
    ~CpuEx() = default;

    using Cpu::reg;
    using Cpu::cycles;
};


class CpuTest : public ::testing::Test, public ::testing::WithParamInterface<TestOpcodeInfo>
{
protected:
    CpuTest()
    {
        memory = new Memory();
        bus = new Bus(memory);
        interrupt = new Interrupt();
        timer = new Timer(nullptr);
        dma = new Dma(nullptr);
        cpu = new CpuEx(bus, dma, interrupt, timer);
    }

    ~CpuTest() override
    {
        delete cpu;
        delete dma;
        delete timer;
        delete interrupt;
        delete bus;
        delete memory;
    }

    void RunInstructionTest(const QString &opcodeName, const QString &opcode);
    void FormatData(const QJsonObject &obj, QString &str);

    Bus *bus;
    CpuEx *cpu;
    Dma *dma;
    Memory *memory;
    Timer *timer;
    Interrupt *interrupt;
    //TestLogger logger;
};


void CpuTest::RunInstructionTest(const QString &opcodeName, const QString &opcode)
{
    QString testName_ = opcodeName + ": ";

    QString filename = QStringLiteral("%1%2.json").arg(JSON_PATH).arg(opcode.toLower());
    QFile jsonFile(filename);
    ASSERT_TRUE(jsonFile.open(QIODevice::ReadOnly)) << qPrintable(testName_ + "Couldn't open " + filename);

    QJsonDocument json = QJsonDocument::fromJson(jsonFile.readAll());
    ASSERT_TRUE(json.isArray()) << qPrintable(testName_);
    QJsonArray array = json.array();

    for (int i = 0; i < array.size(); i++)
    {
        QJsonObject obj = array[i].toObject();

        testName_ = opcodeName + ": " + obj["name"].toString();
        const char *testName = testName_.toLocal8Bit().constData();

        // Set register initial values.
        QJsonObject initial = obj["initial"].toObject();
        cpu->reg.a = initial["a"].toInt();
        cpu->reg.x = initial["x"].toInt();
        cpu->reg.y = initial["y"].toInt();
        cpu->reg.p = initial["p"].toInt();
        cpu->reg.pc = initial["pc"].toInt();
        cpu->reg.sp = initial["s"].toInt();
        cpu->cycles = 0;

        // Set RAM initial values.
        QJsonArray initialRam = initial["ram"].toArray();
        for (int j = 0; j < initialRam.size(); j++)
        {
            QJsonArray pair = initialRam[j].toArray();
            int32_t addr = pair[0].toInt();
            int32_t val = pair[1].toInt();
            ASSERT_GE(addr, 0) << testName;
            ASSERT_LE(addr, 0xFFFF) << testName;
            ASSERT_GE(val, 0) << testName;
            ASSERT_LE(val, 0xFF) << testName;
            memory->Write(addr, val);
        }

        // Run the opcode.
        cpu->Cycle();

        // Verify result register values.
        QJsonObject final = obj["final"].toObject();
        EXPECT_EQ(cpu->reg.a, final["a"].toInt()) << testName;
        EXPECT_EQ(cpu->reg.x, final["x"].toInt()) << testName;
        EXPECT_EQ(cpu->reg.y, final["y"].toInt()) << testName;
        EXPECT_EQ(cpu->reg.p, final["p"].toInt()) << testName;
        EXPECT_EQ(cpu->reg.pc, final["pc"].toInt()) << testName;
        EXPECT_EQ(cpu->reg.sp, final["s"].toInt()) << testName;

        // Verify result RAM values.
        QJsonArray finalRam = final["ram"].toArray();
        for (int j = 0; j < finalRam.size(); j++)
        {
            QJsonArray pair = finalRam[j].toArray();
            int32_t addr = pair[0].toInt();
            int32_t val = pair[1].toInt();
            ASSERT_GE(addr, 0) << testName;
            ASSERT_LE(addr, 0xFFFF) << testName;
            ASSERT_GE(val, 0) << testName;
            ASSERT_LE(val, 0xFF) << testName;
            EXPECT_EQ(memory->Read(addr), val) << testName;
        }

        // Verify timing.
        QJsonArray cycles = obj["cycles"].toArray();
        EXPECT_EQ(cpu->cycles, cycles.size()) << testName;

        // If there were errors, stop processing this opcode. We don't want 10000 errors.
        if (HasNonfatalFailure())
        {
            QString str;
            FormatData(obj, str);
            qDebug("Encountered failure, not continuing.");
            qDebug("Test Data: %s", qPrintable(str));
            return;
        }
    }
}


void CpuTest::FormatData(const QJsonObject &obj, QString &str)
{
    str += "\nname: \"" + obj["name"].toString() + "\"\n";

    QJsonObject initial = obj["initial"].toObject();
    str += "initial: \n";
    str += QStringLiteral("\ta: 0x%1\n").arg(initial["a"].toInt(), 2, 16, QChar('0'));
    str += QStringLiteral("\tx: 0x%1\n").arg(initial["x"].toInt(), 2, 16, QChar('0'));
    str += QStringLiteral("\ty: 0x%1\n").arg(initial["y"].toInt(), 2, 16, QChar('0'));
    uint8_t f = initial["p"].toInt();
    str += QStringLiteral("\tf: 0x%1 (n=%2 v=%3 x=%4 b=%5 d=%6 i=%7 z=%8 c=%9)\n")
        .arg(f, 2, 16, QChar('0'))
        .arg(f >> 7)
        .arg((f >> 6) & 0x01)
        .arg((f >> 5) & 0x01)
        .arg((f >> 4) & 0x01)
        .arg((f >> 3) & 0x01)
        .arg((f >> 2) & 0x01)
        .arg((f >> 1) & 0x01)
        .arg(f & 0x01);
    str += QStringLiteral("\tpc: 0x%1\n").arg(initial["pc"].toInt(), 4, 16, QChar('0'));
    str += QStringLiteral("\tsp: 0x%1\n").arg(initial["s"].toInt(), 4, 16, QChar('0'));

    QJsonArray initalRam = initial["ram"].toArray();
    str += "\tram: \n";
    QStringList initialRamStrings;
    for (int i = 0; i < initalRam.size(); i++)
    {
        QJsonArray pair = initalRam[i].toArray();
        initialRamStrings.append(QStringLiteral("\t\t0x%1 = 0x%2").arg(pair[0].toInt(), 6, 16, QChar('0')).arg(pair[1].toInt(), 2, 16, QChar('0')));
    }
    initialRamStrings.sort();
    str += initialRamStrings.join(QChar('\n')) + "\n";

    QJsonObject final = obj["final"].toObject();
    str += "expected: \n";
    str += QStringLiteral("\ta: 0x%1\n").arg(final["a"].toInt(), 2, 16, QChar('0'));
    str += QStringLiteral("\tx: 0x%1\n").arg(final["x"].toInt(), 2, 16, QChar('0'));
    str += QStringLiteral("\ty: 0x%1\n").arg(final["y"].toInt(), 2, 16, QChar('0'));
    f = final["p"].toInt();
    str += QStringLiteral("\tf: 0x%1 (n=%2 v=%3 x=%4 b=%5 d=%6 i=%7 z=%8 c=%9)\n")
        .arg(f, 2, 16, QChar('0'))
        .arg(f >> 7)
        .arg((f >> 6) & 0x01)
        .arg((f >> 5) & 0x01)
        .arg((f >> 4) & 0x01)
        .arg((f >> 3) & 0x01)
        .arg((f >> 2) & 0x01)
        .arg((f >> 1) & 0x01)
        .arg(f & 0x01);
    str += QStringLiteral("\tpc: 0x%1\n").arg(final["pc"].toInt(), 4, 16, QChar('0'));
    str += QStringLiteral("\tsp: 0x%1\n").arg(final["s"].toInt(), 4, 16, QChar('0'));

    QJsonArray finalRam = final["ram"].toArray();
    str += "\tram: \n";
    QStringList finalRamStrings;
    for (int i = 0; i < finalRam.size(); i++)
    {
        QJsonArray pair = finalRam[i].toArray();
        finalRamStrings.append(QStringLiteral("\t\t0x%1 = 0x%2").arg(pair[0].toInt(), 6, 16, QChar('0')).arg(pair[1].toInt(), 2, 16, QChar('0')));
    }
    finalRamStrings.sort();
    str += finalRamStrings.join(QChar('\n')) + "\n";

    str += "actual: \n";
    str += QStringLiteral("\ta: 0x%1\n").arg(cpu->reg.a, 2, 16, QChar('0'));
    str += QStringLiteral("\tx: 0x%1\n").arg(cpu->reg.x, 2, 16, QChar('0'));
    str += QStringLiteral("\ty: 0x%1\n").arg(cpu->reg.y, 2, 16, QChar('0'));
    f = cpu->reg.p;
    str += QStringLiteral("\tf: 0x%1 (n=%2 v=%3 x=%4 b=%5 d=%6 i=%7 z=%8 c=%9)\n")
        .arg(f, 2, 16, QChar('0'))
        .arg(f >> 7)
        .arg((f >> 6) & 0x01)
        .arg((f >> 5) & 0x01)
        .arg((f >> 4) & 0x01)
        .arg((f >> 3) & 0x01)
        .arg((f >> 2) & 0x01)
        .arg((f >> 1) & 0x01)
        .arg(f & 0x01);
    str += QStringLiteral("\tpc: 0x%1\n").arg(cpu->reg.pc, 4, 16, QChar('0'));
    str += QStringLiteral("\tsp: 0x%1\n").arg(cpu->reg.sp, 4, 16, QChar('0'));

    str += "\tram: \n";
    QStringList expectedRamStrings;
    for (int i = 0; i < finalRam.size(); i++)
    {
        QJsonArray pair = finalRam[i].toArray();
        expectedRamStrings.append(QStringLiteral("\t\t0x%1 = 0x%2").arg(pair[0].toInt(), 6, 16, QChar('0')).arg(memory->Read(pair[0].toInt()), 2, 16, QChar('0')));
    }
    expectedRamStrings.sort();
    str += expectedRamStrings.join(QChar('\n')) + "\n";
}


// Get implemented opcodes. Only add tests that have test files.
std::vector<TestOpcodeInfo> GetTestingOpcodes()
{
    std::vector<TestOpcodeInfo> info;
    info.reserve(256);

    uint8_t implemented[] = {
        0xAA, 0x8A, 0xA8, 0x98, 0x9A, 0xBA,
        0xA9, 0xA1, 0xA5, 0xAD, 0xB1, 0xB5, 0xB9, 0xBD,
        0xA2, 0xA6, 0xAE, 0xB6, 0xBE,
        0xA0, 0xA4, 0xAC, 0xB4, 0xBC,
        0x81, 0x85, 0x8D, 0x91, 0x95, 0x99, 0x9D,
        0x86, 0x8E, 0x96,
        0x84, 0x8C, 0x94,
        0x48, 0x08, 0x68, 0x28,
        0x29, 0x21, 0x25, 0x2D, 0x31, 0x35, 0x39, 0x3D,
        0x09, 0x01, 0x05, 0x0D, 0x11, 0x15, 0x19, 0x1D,
        0x49, 0x41, 0x45, 0x4D, 0x51, 0x55, 0x59, 0x5D,
        0x69, 0x61, 0x65, 0x6D, 0x71, 0x75, 0x79, 0x7D,
        0xE9, 0xE1, 0xE5, 0xED, 0xF1, 0xF5, 0xF9, 0xFD,
        0xC9, 0xC1, 0xC5, 0xCD, 0xD1, 0xD5, 0xD9, 0xDD,
        0xE0, 0xE4, 0xEC, 0xC0, 0xC4, 0xCC,
        0xC6, 0xCE, 0xD6, 0xDE, 0xCA, 0x88,
        0xE6, 0xEE, 0xF6, 0xFE, 0xE8, 0xC8,
        0x24, 0x2C,
        0x06, 0x0A, 0x0E, 0x16, 0x1E,
        0x46, 0x4A, 0x4E, 0x56, 0x5E,
        0x26, 0x2A, 0x2E, 0x36, 0x3E,
        0x66, 0x6A, 0x6E, 0x76, 0x7E,
        0x10, 0x30, 0x50, 0x70, 0x90, 0xB0, 0xD0, 0xF0,
        0x4C, 0x6C, 0x20, 0x40, 0x60, 0x00,
        0x18, 0x38, 0x58, 0x78, 0xB8, 0xD8, 0xF8,
        0x04, 0x0C, 0x14, 0x1A, 0x1C, 0x34, 0x3A, 0x3C, 0x44, 0x54, 0x5A, 0x5C, 0x64, 0x74, 0x7A, 0x7C, 0x80, 0x82, 0x89, 0xC2, 0xD4, 0xDA, 0xDC, 0xE2, 0xEA, 0xF4, 0xFA, 0xFC,
        0x03, 0x07, 0x0F, 0x13, 0x17, 0x1B, 0x1F,
        0x23, 0x27, 0x2F, 0x33, 0x37, 0x3B, 0x3F,
        0x43, 0x47, 0x4F, 0x53, 0x57, 0x5B, 0x5F,
        0x63, 0x67, 0x6F, 0x73, 0x77, 0x7B, 0x7F,
        0xC3, 0xC7, 0xCF, 0xD3, 0xD7, 0xDB, 0xDF,
        0xE3, 0xE7, 0xEF, 0xF3, 0xF7, 0xFB, 0xFF,
        0x83, 0x87, 0x8F, 0x97,
        0xA3, 0xA7, 0xAF, 0xB3, 0xB7, 0xBF,
        0x0B, 0x2B, 0x4B, 0x6B,
    };

    for (uint8_t i : implemented)
        info.push_back(TestOpcodeTable[i]);

    //info.insert(info.end(), TestOpcodeTable.begin(), TestOpcodeTable.end());

    return info;
}


INSTANTIATE_TEST_SUITE_P(
    Opcodes,
    CpuTest,
    ::testing::ValuesIn(GetTestingOpcodes()),
    [](const ::testing::TestParamInfo<TestOpcodeInfo> &info) {
        return (QString(info.param.opcode).replace(' ', '_') + "_" + info.param.name).toStdString();
    }
);


TEST_P(CpuTest, Opcode) {
    const TestOpcodeInfo &op = GetParam();
    RunInstructionTest(op.name, op.opcode);
}


}