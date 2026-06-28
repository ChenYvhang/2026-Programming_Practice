#include "parser/cppparser.h"
#include <QRegularExpression>
#include <QStringList>
#include <QMap>
#include <QSet>
#include <algorithm>


// 注释剥离（预处理）
QString CppParser::stripComments(const QString &code)
{
    QString out;
    out.reserve(code.size());
    const int N = code.size();

    int i = 0;
    while (i < N) {
        QChar ch = code[i];

        // 字符串
        if (ch == QLatin1Char('"')) {
            out.append(ch);
            ++i;
            while (i < N) {
                QChar sc = code[i];
                if (sc == QLatin1Char('\\') && i + 1 < N) {
                    // 转义序列：保留反斜杠和下一个字符
                    out.append(code[i]);
                    out.append(code[i + 1]);
                    i += 2;
                } else if (sc == QLatin1Char('"')) {
                    out.append(sc);
                    ++i;
                    break;   // 字符串结束
                } else {
                    out.append(sc);
                    ++i;
                }
            }
            continue;
        }

        // 字符
        if (ch == QLatin1Char('\'')) {
            out.append(ch);
            ++i;
            while (i < N) {
                QChar sc = code[i];
                if (sc == QLatin1Char('\\') && i + 1 < N) {
                    out.append(code[i]);
                    out.append(code[i + 1]);
                    i += 2;
                } else if (sc == QLatin1Char('\'')) {
                    out.append(sc);
                    ++i;
                    break;
                } else {
                    out.append(sc);
                    ++i;
                }
            }
            continue;
        }

        // 单行注释
        if (ch == QLatin1Char('/') && i + 1 < N && code[i + 1] == QLatin1Char('/')) {
            // 将//及其后到换行符之前的所有内容替换为空格
            out.append(QLatin1Char(' '));
            out.append(QLatin1Char(' '));
            i += 2;
            while (i < N && code[i] != QLatin1Char('\n')) {
                out.append(QLatin1Char(' '));
                ++i;
            }
            // 换行符保留，将在下一次循环迭代中添加
            continue;
        }

        // 多行注释
        if (ch == QLatin1Char('/') && i + 1 < N && code[i + 1] == QLatin1Char('*')) {
            out.append(QLatin1Char(' '));
            out.append(QLatin1Char(' '));
            i += 2;
            while (i < N) {
                if (code[i] == QLatin1Char('*') && i + 1 < N
                    && code[i + 1] == QLatin1Char('/')) {
                    out.append(QLatin1Char(' '));
                    out.append(QLatin1Char(' '));
                    i += 2;
                    break;
                }
                if (code[i] == QLatin1Char('\n')) {
                    out.append(QLatin1Char('\n'));
                } else {
                    out.append(QLatin1Char(' '));
                }
                ++i;
            }
            continue;
        }

        // 其他
        out.append(ch);
        ++i;
    }

    return out;
}


// 公共接口
ParseResult CppParser::parse(const QString &code) {
    m_code = stripComments(code);
    m_result = ParseResult{};
    extractClasses();
    if (!m_result.classes.isEmpty()) {
        computeLayouts();
    }
    extractObjects();
    buildTypeTable();
    detectPolymorphism();
    extractExecutionSteps();
    return m_result;
}


// 继承辅助函数
bool CppParser::derivesFrom(const ClassInfo &derived, const QString &baseName) const {
    for (const auto &base : derived.baseClasses) {
        if (base.baseName == baseName)
            return true;
        // 递归检查基类的基类
        for (const auto &ci : m_result.classes) {
            if (ci.name == base.baseName) {
                if (derivesFrom(ci, baseName))
                    return true;
            }
        }
    }
    return false;
}


// 类/结构体提取
void CppParser::extractClasses() {
    // 匹配class和struct
    QRegularExpression clsRe(
        R"((class|struct)\s+(\w+)\s*(?::\s*(.+?))?\s*\{)");
    QMap<int, int> bracePositions; // 开括号位置 -> 类索引

    auto it = clsRe.globalMatch(m_code);
    while (it.hasNext()) {
        auto match = it.next();
        ClassInfo info;
        info.name = match.captured(2);
        info.isStruct = (match.captured(1) == "struct");

        // 记录关键字和类名代码位置，用于编辑器高亮
        info.classKeywordRange.startPos = match.capturedStart(1);
        info.classKeywordRange.endPos   = match.capturedEnd(1);
        info.classNameRange.startPos    = match.capturedStart(2);
        info.classNameRange.endPos      = match.capturedEnd(2);

        // 高亮标记类/结构体名称
        HighlightToken classToken;
        classToken.range = info.classNameRange;
        classToken.kind  = HighlightKind::ClassName;
        classToken.text  = info.name;
        m_result.highlightTokens.append(classToken);

        // 解析基类子句
        QString baseClause = match.captured(3).trimmed();
        if (!baseClause.isEmpty()) {
            info.baseClasses = parseBaseClause(baseClause);

            // 高亮标记基类子句中的每个基类名称
            int clauseStart = match.capturedStart(3);
            int clauseEnd   = match.capturedEnd(3);
            for (const auto &base : info.baseClasses) {
                QRegularExpression baseNameRe(
                    QString(R"(\b%1\b)").arg(base.baseName));
                auto bm = baseNameRe.match(m_code, clauseStart);
                if (bm.hasMatch() && bm.capturedStart() < clauseEnd) {
                    HighlightToken iht;
                    iht.range.startPos = bm.capturedStart();
                    iht.range.endPos   = bm.capturedEnd();
                    iht.kind = HighlightKind::Inheritance;
                    iht.text = base.baseName;
                    m_result.highlightTokens.append(iht);
                }
            }
        }

        // 检查是否为 final 类
        info.isFinal = m_code.mid(match.capturedStart(),
                                   match.capturedLength()).contains("final");

        info.hasVirtual = false;
        bracePositions[match.capturedEnd() - 1] = m_result.classes.size();
        m_result.classes.append(info);
    }

    // 为每个类提取体并解析成员
    for (auto bpit = bracePositions.begin(); bpit != bracePositions.end(); ++bpit) {
        int openBrace = bpit.key();
        int depth = 1;
        int closeBrace = openBrace + 1;
        while (closeBrace < m_code.size() && depth > 0) {
            if (m_code[closeBrace] == '{') depth++;
            else if (m_code[closeBrace] == '}') depth--;
            closeBrace++;
        }
        int classIdx = bpit.value();
        QString body = m_code.mid(openBrace + 1, closeBrace - openBrace - 2);

        int bodyOffset = openBrace + 1; // 将类体相对位置转换为完整源代码中的绝对位置。

        m_result.classes[classIdx].virtualFuncs =
            extractVirtualFuncs(body, m_result.classes[classIdx].name, bodyOffset);
        m_result.classes[classIdx].nonVirtualFuncs =
            extractNonVirtualFuncs(body, m_result.classes[classIdx].name);
        m_result.classes[classIdx].memberVars = extractMemberVars(body);
    }
}



// 基类子句解析（多重继承 + 虚拟继承）
QVector<InheritanceInfo> CppParser::parseBaseClause(const QString &clause) {
    QVector<InheritanceInfo> bases;
    // 按逗号分割，同时考虑模板尖括号嵌套深度
    QStringList parts;
    int depth = 0;
    int start = 0;
    for (int i = 0; i < clause.size(); ++i) {
        if (clause[i] == '<') depth++;
        else if (clause[i] == '>') depth--;
        else if (clause[i] == ',' && depth == 0) {
            parts.append(clause.mid(start, i - start).trimmed());
            start = i + 1;
        }
    }
    parts.append(clause.mid(start).trimmed());

    for (const auto &part : parts) {
        InheritanceInfo info;
        QString p = part.trimmed();
        if (p.isEmpty()) continue;

        // 检查虚拟继承
        if (p.startsWith("virtual")) {
            info.isVirtual = true;
            p = p.mid(7).trimmed();
        }

        // 检查访问说明符
        if (p.startsWith("public")) {
            info.access = AccessSpec::Public;
            p = p.mid(6).trimmed();
        } else if (p.startsWith("protected")) {
            info.access = AccessSpec::Protected;
            p = p.mid(9).trimmed();
        } else if (p.startsWith("private")) {
            info.access = AccessSpec::Private;
            p = p.mid(7).trimmed();
        } else {
            info.access = AccessSpec::Public;
        }

        // 再次检查 virtual
        if (!info.isVirtual && p.startsWith("virtual")) {
            info.isVirtual = true;
            p = p.mid(7).trimmed();
        }

        info.baseName = p;
        if (!info.baseName.isEmpty())
            bases.append(info);
    }
    return bases;
}



// 虚函数提取
QVector<VirtualFunc> CppParser::extractVirtualFuncs(const QString &classBody,
                                                      const QString &className,
                                                      int bodyOffset) {
    QVector<VirtualFunc> funcs;

    // 模式 1：显式 "virtual" 关键字
    QRegularExpression vfRe(
        R"(virtual\s+(\w+(?:\s*[\*\&])?)\s+(\w+)\s*\(([^)]*)\)\s*(const)?\s*(?:override)?\s*(?:final)?\s*(?:=\s*0)?\s*[\{;])");

    // 模式 2：不带 "virtual" 的 "override"/"final"（派生类覆写）
    QRegularExpression overrideRe(
        R"((\w+(?:\s*[\*\&])?)\s+(\w+)\s*\(([^)]*)\)\s*(const)?\s*(override|final)\s*(?:=\s*0)?\s*[\{;])");

    QStringList kw = {"if","while","for","switch","return","delete",
                      "sizeof","typedef","using","namespace","class","struct","enum",
                      "static_cast","dynamic_cast","const_cast","reinterpret_cast",
                      "const","static","extern","register","volatile",
                      "virtual","override","new","final",
                      "template","typename","explicit",
                      "friend","inline","noexcept","nullptr",
                      "thread_local","constexpr","consteval","constinit",
                      "mutable","export","requires","concept"};
    int idx = 0;

    // 辅助 lambda：添加虚函数
    auto addVFunc = [&](const QString &retType, const QString &funcName,
                         const QString &params, const QString &fullMatch) {
        if (kw.contains(retType) || kw.contains(funcName)) return;
        VirtualFunc vf;
        vf.name = funcName;
        vf.signature = QString("%1 %2(%3)").arg(retType, funcName, params);
        vf.className = className;
        vf.isOverride = fullMatch.contains("override");
        vf.isPure = fullMatch.contains("= 0");
        vf.isFinal = fullMatch.contains("final");
        vf.isDestructor = false;
        vf.vtableIndex = idx++;
        funcs.append(vf);
    };

    // 匹配显式虚函数
    auto it = vfRe.globalMatch(classBody);
    while (it.hasNext()) {
        auto m = it.next();
        addVFunc(m.captured(1), m.captured(2), m.captured(3), m.captured(0));

        // 高亮标记函数名
        HighlightToken vht;
        vht.range.startPos = m.capturedStart(2) + bodyOffset;
        vht.range.endPos   = m.capturedEnd(2)   + bodyOffset;
        vht.kind = HighlightKind::VirtualFunc;
        vht.text = m.captured(2);
        m_result.highlightTokens.append(vht);
    }

    // 匹配 override/final 函数
    auto it2 = overrideRe.globalMatch(classBody);
    while (it2.hasNext()) {
        auto m = it2.next();
        if (m.captured(0).contains("virtual")) continue;
        addVFunc(m.captured(1), m.captured(2), m.captured(3), m.captured(0));

        // 高亮标记函数名
        HighlightToken vht;
        vht.range.startPos = m.capturedStart(2) + bodyOffset;
        vht.range.endPos   = m.capturedEnd(2)   + bodyOffset;
        vht.kind = HighlightKind::VirtualFunc;
        vht.text = m.captured(2);
        m_result.highlightTokens.append(vht);
    }

    // 虚析构函数模式
    QRegularExpression vdtorRe(
        R"(virtual\s+~(\w+)\s*\(\s*(?:void)?\s*\)\s*(?:override)?\s*(?:final)?\s*(?:=\s*(?:0|default))?\s*[\{;])");
    auto dit = vdtorRe.globalMatch(classBody);
    while (dit.hasNext()) {
        auto m = dit.next();
        if (m.captured(1) == className) {
            VirtualFunc vf;
            vf.name = "~" + className;
            vf.signature = QString("~%1()").arg(className);
            vf.className = className;
            vf.isOverride = classBody.contains(
                QRegularExpression(QString("~%1.*override").arg(className)));
            vf.isPure = m.captured(0).contains("= 0");
            vf.isFinal = m.captured(0).contains("final");
            vf.isDestructor = true;
            vf.vtableIndex = idx++;
            funcs.append(vf);

            // 高亮标记析构函数名
            HighlightToken vht;
            vht.range.startPos = m.capturedStart(1) - 1 + bodyOffset; // 包含 '~'
            vht.range.endPos   = m.capturedEnd(1) + bodyOffset;
            vht.kind = HighlightKind::VirtualFunc;
            vht.text = vf.name;
            m_result.highlightTokens.append(vht);
        }
    }

    return funcs;
}


// 非虚函数提取
QVector<NonVirtualFunc> CppParser::extractNonVirtualFuncs(const QString &classBody,
                                                            const QString &className) {
    QVector<NonVirtualFunc> funcs;

    // 匹配成员函数声明
    QRegularExpression mfRe(
        R"((\w+(?:\s*[\*\&])?)\s+(\w+)\s*\(([^)]*)\)\s*(const)?\s*[\{;])");

    QStringList kw = {"if","while","for","switch","return","delete",
                      "sizeof","typedef","using","namespace","class","struct","enum",
                      "virtual","override","new","final",
                      "template","typename","explicit",
                      "friend","inline","noexcept","nullptr",
                      "thread_local","constexpr","consteval","constinit",
                      "mutable","export","requires","concept",
                      "static_cast","dynamic_cast","const_cast","reinterpret_cast",
                      "const","static","extern","register","volatile",
                      "auto","unsigned","signed"};

    // 构建已知虚函数名称集合
    QSet<QString> vfNames;
    for (const auto &ci : m_result.classes) {
        if (ci.name == className) {
            for (const auto &vf : ci.virtualFuncs)
                vfNames.insert(vf.name);
            break;
        }
    }

    auto it = mfRe.globalMatch(classBody);
    while (it.hasNext()) {
        auto m = it.next();
        QString retType = m.captured(1);
        QString funcName = m.captured(2);
        QString params = m.captured(3);

        // 跳过作为返回类型或函数名的关键字
        if (kw.contains(retType) || kw.contains(funcName))
            continue;

        // 跳过构造函数和析构函数
        if (funcName == className || funcName.startsWith('~'))
            continue;

        // 如果已被捕获为虚函数，跳过
        if (vfNames.contains(funcName))
            continue;

        // 如果完整匹配包含virtual/override/final关键字，跳过
        QString fullMatch = m.captured(0);
        if (fullMatch.contains(QRegularExpression(R"(\b(?:virtual|override|final)\b)")))
            continue;

        // 避免非虚函数中的重复项
        bool dup = false;
        for (const auto &f : funcs) {
            if (f.name == funcName) { dup = true; break; }
        }
        if (dup) continue;

        NonVirtualFunc nvf;
        nvf.name = funcName;
        nvf.signature = QString("%1 %2(%3)").arg(retType, funcName, params);
        nvf.className = className;
        funcs.append(nvf);
    }

    return funcs;
}



// 成员变量提取
QVector<MemberVar> CppParser::extractMemberVars(const QString &classBody) {
    QVector<MemberVar> vars;
    QRegularExpression memberRe(
        R"(^\s*(\w+(?:\s*[\*\&])?)\s+(\w+)\s*(?:=.*)?\s*;)",
        QRegularExpression::MultilineOption);
    auto it = memberRe.globalMatch(classBody);

    // 收集访问说明符区域
    QStringList kwExcludes = {
        "virtual", "return", "typedef", "if", "while", "for", "switch",
        "case", "default", "break", "continue", "goto", "catch", "throw",
        "using", "namespace", "template", "class", "struct", "enum",
        "const", "static", "extern", "auto", "register", "volatile",
        "delete", "sizeof", "new", "explicit", "friend", "inline"
    };

    while (it.hasNext()) {
        auto m = it.next();
        QString line = m.captured(0);
        QString typeName = m.captured(1);
        QString varName = m.captured(2);

        // 跳过关键字
        if (kwExcludes.contains(typeName) || kwExcludes.contains(varName))
            continue;
        // 跳过函数声明
        if (line.contains('(') && line.indexOf('(') < line.indexOf(';'))
            continue;

        MemberVar mv;
        mv.type = typeName;
        mv.name = varName;
        mv.size = estimateTypeSize(typeName);
        mv.alignment = estimateAlignment(typeName);
        mv.offset = 0; // 稍后在 computeAlignment 中计算
        vars.append(mv);
    }
    return vars;
}



// 类型大小和对齐估算
int CppParser::estimateTypeSize(const QString &type) {
    QString t = type.trimmed();
    if (t.endsWith('*') || t.endsWith('&')) return PTR_SIZE;
    if (t == "int" || t == "unsigned" || t == "unsigned int" || t == "float")
        return 4;
    if (t == "double" || t == "long" || t == "long long" || t == "int64_t"
        || t == "uint64_t")
        return 8;
    if (t == "char" || t == "bool" || t == "int8_t" || t == "uint8_t")
        return 1;
    if (t == "short" || t == "int16_t" || t == "uint16_t") return 2;
    if (t == "int32_t" || t == "uint32_t") return 4;
    // 用户自定义类型
    return 8;
}

int CppParser::estimateAlignment(const QString &type) {
    QString t = type.trimmed();
    if (t.endsWith('*') || t.endsWith('&')) return PTR_SIZE;
    if (t == "char" || t == "bool" || t == "int8_t" || t == "uint8_t")
        return 1;
    if (t == "short" || t == "int16_t" || t == "uint16_t") return 2;
    if (t == "int" || t == "unsigned" || t == "unsigned int" || t == "float"
        || t == "int32_t" || t == "uint32_t")
        return 4;
    // 其余类型：8 字节对齐
    return 8;
}



// 布局计算
void CppParser::computeLayouts() {
    // 按依赖顺序处理类（基类优先于派生类）
    QMap<QString, int> classIndex;
    for (int i = 0; i < m_result.classes.size(); ++i)
        classIndex[m_result.classes[i].name] = i;

    bool changed = true;
    int passLimit = m_result.classes.size() * 2;
    int passes = 0;
    while (changed && passes < passLimit) {
        changed = false;
        passes++;
        for (int i = 0; i < m_result.classes.size(); ++i) {
            auto &ci = m_result.classes[i];
            if (ci.objectSize > 0) continue; // 已计算

            // 检查所有基类是否已计算
            bool basesReady = true;
            for (const auto &base : ci.baseClasses) {
                if (classIndex.contains(base.baseName)) {
                    int bi = classIndex[base.baseName];
                    if (m_result.classes[bi].objectSize == 0
                        && m_result.classes[bi].name != ci.name) {
                        basesReady = false;
                        break;
                    }
                }
            }
            if (!basesReady) continue;

            computeAlignment(ci);
            changed = true;
        }
    }

    // 为包含虚函数的类计算虚表布局
    for (int i = 0; i < m_result.classes.size(); ++i) {
        auto &ci = m_result.classes[i];
        if (!ci.hasVirtual && !ci.hasVirtualBase) continue;

        // 检查此类是否继承自已有虚表的基类
        bool extendsBaseVtable = false;
        for (const auto &base : ci.baseClasses) {
            if (classIndex.contains(base.baseName)) {
                if (m_result.classes[classIndex[base.baseName]].hasVirtual) {
                    extendsBaseVtable = true;
                    break;
                }
            }
        }

        // 仅在未继承基类虚表时创建独立的主虚表
        if (!ci.virtualFuncs.isEmpty() && !extendsBaseVtable) {
            VTableLayout vtl;
            vtl.ownerClass = ci.name;
            vtl.introClass = ci.name;
            vtl.vptrOffset = 0;
            for (int vi = 0; vi < ci.virtualFuncs.size(); ++vi) {
                VTableEntry entry;
                entry.index = vi;
                entry.funcName = ci.virtualFuncs[vi].name;
                entry.className = ci.name;
                entry.isThunk = false;
                vtl.entries.append(entry);
            }
            ci.vtables.append(vtl);
        }

        // 对每个有虚函数的基类，引用其虚表
        for (const auto &base : ci.baseClasses) {
            if (!classIndex.contains(base.baseName)) continue;
            const auto &baseCi = m_result.classes[classIndex[base.baseName]];
            if (baseCi.hasVirtual) {
                // 在多重继承中，每个有虚函数的基类都有自己的 vptr 子对象
                VTableLayout vtl;
                vtl.ownerClass = base.baseName;
                vtl.introClass = base.baseName;
                vtl.vptrOffset = 0; // 在多重继承中根据子对象偏移调整

                // 跟踪哪些基类条目被派生类覆写
                QSet<QString> overriddenNames;

                // 复制基类虚表条目，替换被覆写的条目
                for (const auto &baseVtl : baseCi.vtables) {
                    for (const auto &entry : baseVtl.entries) {
                        VTableEntry e = entry;
                        // 派生类中同名的虚函数覆盖基类虚函数
                        for (const auto &dvf : ci.virtualFuncs) {
                            if (dvf.name == entry.funcName) {
                                e.funcName = dvf.name;
                                e.className = ci.name;
                                overriddenNames.insert(dvf.name);
                            }
                        }
                        vtl.entries.append(e);
                    }
                }

                // 追加派生类的新增虚函数（非覆写）
                int nextIdx = vtl.entries.size();
                for (const auto &dvf : ci.virtualFuncs) {
                    if (!overriddenNames.contains(dvf.name)) {
                        VTableEntry newEntry;
                        newEntry.index = nextIdx++;
                        newEntry.funcName = dvf.name;
                        newEntry.className = ci.name;
                        newEntry.isThunk = false;
                        vtl.entries.append(newEntry);
                    }
                }

                // 避免同一基类的虚表重复
                bool already = false;
                for (const auto &existing : ci.vtables) {
                    if (existing.ownerClass == vtl.ownerClass) {
                        already = true;
                        break;
                    }
                }
                if (!already)
                    ci.vtables.append(vtl);
            }
        }
    }
}

void CppParser::computeAlignment(ClassInfo &ci) {
    // 判断类是否有自己的虚函数
    bool hasOwnVirtual = !ci.virtualFuncs.isEmpty();
    ci.hasVirtual = hasOwnVirtual;

    // 检查基类的虚拟继承和虚函数
    QMap<QString, int> classIndex;
    for (int i = 0; i < m_result.classes.size(); ++i)
        classIndex[m_result.classes[i].name] = i;

    bool inheritsVirtual = false;
    for (const auto &base : ci.baseClasses) {
        if (base.isVirtual) {
            ci.hasVirtualBase = true;
        }
        if (classIndex.contains(base.baseName)) {
            const auto &baseCi = m_result.classes[classIndex[base.baseName]];
            if (baseCi.hasVirtual || baseCi.hasVirtualBase) {
                ci.hasVirtual = true;
                inheritsVirtual = true;
            }
            if (baseCi.hasVirtualBase) {
                ci.hasVirtualBase = true;
            }
        }
    }

    // 计算带对齐的成员布局
    // 起始偏移位于所有非虚基类子对象之后
    int currentOffset = 0;

    for (const auto &base : ci.baseClasses) {
        if (!base.isVirtual && classIndex.contains(base.baseName)) {
            currentOffset += m_result.classes[classIndex[base.baseName]].objectSize;
        }
    }

    // 仅在类引入自己的虚函数且没有基类提供 vptr 时， vptr 才位于偏移 0
    ci.hasOwnVptr = hasOwnVirtual && !inheritsVirtual;
    if (ci.hasOwnVptr) {
        currentOffset += PTR_SIZE;
    }

    // 查找最大对齐要求
    int maxAlign = ci.hasVirtual ? PTR_SIZE : 1;

    for (int mi = 0; mi < ci.memberVars.size(); ++mi) {
        auto &mv = ci.memberVars[mi];
        int align = mv.alignment;
        if (align > maxAlign) maxAlign = align;

        // 将当前偏移对齐到成员对齐要求
        int padding = (align - (currentOffset % align)) % align;
        currentOffset += padding;

        mv.offset = currentOffset;
        currentOffset += mv.size;
    }

    // 将总大小对齐到最大对齐要求
    int tailPadding = (maxAlign - (currentOffset % maxAlign)) % maxAlign;
    ci.objectSize = currentOffset + tailPadding;
    ci.alignment = maxAlign;
}



// 对象实例检测
void CppParser::extractObjects() {
    int addrCounter = 0x1000;

    // 栈分配：TypeName varName; 或 TypeName varName(args);
    QRegularExpression stackRe(R"((\w+)\s+(\w+)\s*(?:\([^)]*\))?\s*;)");
    auto it = stackRe.globalMatch(m_code);
    QStringList kw = {
        "if","while","for","switch","return","delete","int","float",
        "double","char","void","bool","long","short","unsigned","signed",
        "sizeof","typedef","using","namespace","class","struct","enum",
        "const","auto","static","extern","virtual","override","new",
        "final","register","volatile","template","typename","explicit",
        "friend","inline","noexcept","nullptr","thread_local","constexpr",
        "consteval","constinit","mutable","export","requires","concept"
    };

    while (it.hasNext()) {
        auto m = it.next();
        QString typeName = m.captured(1);
        QString varName = m.captured(2);
        if (kw.contains(typeName) || kw.contains(varName)) continue;

        for (const auto &ci : m_result.classes) {
            if (ci.name == typeName) {
                ObjectInstance obj;
                obj.name = varName;
                obj.className = typeName;
                obj.allocType = AllocType::Stack;
                obj.size = ci.objectSize;
                obj.address = addrCounter;
                addrCounter += obj.size + 16;

                // 记录对象变量名位置
                obj.objectNameRange.startPos = m.capturedStart(2);
                obj.objectNameRange.endPos   = m.capturedEnd(2);

                m_result.objects.append(obj);

                // 高亮标记栈分配对象名称
                HighlightToken oht;
                oht.range = obj.objectNameRange;
                oht.kind  = HighlightKind::ObjectName;
                oht.text  = varName;
                m_result.highlightTokens.append(oht);

                break;
            }
        }
    }

    // C 风格数组
    QRegularExpression arrayRe(R"((\w+)\s+(\w+)\s*\[\s*([^\]]+?)\s*\]\s*;)");
    auto arit = arrayRe.globalMatch(m_code);
    while (arit.hasNext()) {
        auto m = arit.next();
        QString typeName = m.captured(1);
        QString arrName  = m.captured(2);
        QString sizeExpr = m.captured(3).trimmed();
        if (kw.contains(typeName) || kw.contains(arrName)) continue;

        for (const auto &ci : m_result.classes) {
            if (ci.name == typeName) {
                bool ok = false;
                int count = sizeExpr.toInt(&ok);
                if (ok) {
                    if (count <= 0 || count > 100) break;
                } else {
                    count = 1; // 表达式：单个代表
                }

                for (int i = 0; i < count; ++i) {
                    ObjectInstance obj;
                    obj.name = ok ? QStringLiteral("%1[%2]").arg(arrName).arg(i)
                                  : QStringLiteral("%1[...]").arg(arrName);
                    obj.className = typeName;
                    obj.allocType = AllocType::Stack;
                    obj.size = ci.objectSize;
                    obj.address = addrCounter;
                    addrCounter += obj.size + 16;
                    obj.objectNameRange.startPos = m.capturedStart(2);
                    obj.objectNameRange.endPos   = m.capturedEnd(2);
                    m_result.objects.append(obj);

                    HighlightToken oht;
                    oht.range = obj.objectNameRange;
                    oht.kind  = HighlightKind::ObjectName;
                    oht.text  = obj.name;
                    m_result.highlightTokens.append(oht);
                }
                break;
            }
        }
    }

    // 堆分配（TypeName *ptr = newxx）
    QRegularExpression heapRe(
        R"((\w+)\s*\*\s*(\w+)\s*=\s*new\s+(\w+))");
    auto hit = heapRe.globalMatch(m_code);
    while (hit.hasNext()) {
        auto m = hit.next();
        QString ptrType = m.captured(1);
        QString ptrName = m.captured(2);
        QString objType = m.captured(3);
        for (const auto &ci : m_result.classes) {
            if (ci.name == objType) {
                ObjectInstance obj;
                obj.name = ptrName;
                obj.className = objType;
                obj.ptrType = ptrType;
                obj.allocType = AllocType::Heap;
                obj.size = ci.objectSize;
                obj.address = 0x8000 + (addrCounter - 0x1000);
                addrCounter += obj.size + 16;

                // 记录指针变量名位置
                obj.objectNameRange.startPos = m.capturedStart(2);
                obj.objectNameRange.endPos   = m.capturedEnd(2);

                m_result.objects.append(obj);

                // 高亮标记堆分配对象（指针）名称
                HighlightToken oht;
                oht.range = obj.objectNameRange;
                oht.kind  = HighlightKind::ObjectName;
                oht.text  = ptrName;
                m_result.highlightTokens.append(oht);

                break;
            }
        }
    }

    // 构建容器-元素类型映射

    QMap<QString, QString> containerElemType;
    QRegularExpression ctrDeclRe(
        R"((?:std::)?vector\s*<\s*(\w+)\s*\*\s*>\s+(\w+)\s*)");
    auto cdit = ctrDeclRe.globalMatch(m_code);
    while (cdit.hasNext()) {
        auto m = cdit.next();
        containerElemType[m.captured(2)] = m.captured(1);
    }
    // 匹配 vector<unique_ptr<Type>>
    QRegularExpression ctrUPRe(
        R"((?:std::)?vector\s*<\s*std::unique_ptr\s*<\s*(\w+)\s*>\s*>\s+(\w+)\s*)");
    auto cupit = ctrUPRe.globalMatch(m_code);
    while (cupit.hasNext()) {
        auto m = cupit.next();
        containerElemType[m.captured(2)] = m.captured(1);
    }

    // 通过 push_back(new ClassName) 创建的堆对象
    QRegularExpression pushbackRe(
        R"((\w+)\.push_back\s*\(\s*new\s+(\w+)\s*\([^)]*\)\s*\))");
    auto pbit = pushbackRe.globalMatch(m_code);
    int pushbackIdx = 0;
    while (pbit.hasNext()) {
        auto m = pbit.next();
        QString containerName = m.captured(1);
        QString objType = m.captured(2);
        if (kw.contains(objType)) continue;
        for (const auto &ci : m_result.classes) {
            if (ci.name == objType) {
                ObjectInstance obj;
                obj.name = QStringLiteral("%1[%2]").arg(containerName).arg(pushbackIdx);
                obj.className = objType;
                obj.ptrType = containerElemType.value(containerName);
                obj.allocType = AllocType::Heap;
                obj.size = ci.objectSize;
                obj.address = 0x8000 + (addrCounter - 0x1000);
                addrCounter += obj.size + 16;

                obj.objectNameRange.startPos = m.capturedStart(2);
                obj.objectNameRange.endPos   = m.capturedEnd(2);

                m_result.objects.append(obj);

                HighlightToken oht;
                oht.range = obj.objectNameRange;
                oht.kind  = HighlightKind::ObjectName;
                oht.text  = obj.name;
                m_result.highlightTokens.append(oht);

                pushbackIdx++;
                break;
            }
        }
    }

    // 通过 unique_ptr<Type> name = make_unique<Derived> 创建的堆对象
    QRegularExpression uniqueFullRe(
        R"(std::unique_ptr\s*<\s*(\w+)\s*>\s+(\w+)\s*=\s*std::make_unique\s*<\s*(\w+)\s*>\s*\([^)]*\))");
    auto ufit = uniqueFullRe.globalMatch(m_code);
    int muIdx = 0;
    while (ufit.hasNext()) {
        auto m = ufit.next();
        QString ptrType = m.captured(1);
        QString varName = m.captured(2);
        QString objType = m.captured(3);
        if (kw.contains(objType)) continue;
        for (const auto &ci : m_result.classes) {
            if (ci.name == objType) {
                ObjectInstance obj;
                obj.name = varName;
                obj.className = objType;
                obj.ptrType = ptrType;
                obj.allocType = AllocType::Heap;
                obj.size = ci.objectSize;
                obj.address = 0x8000 + (addrCounter - 0x1000);
                addrCounter += obj.size + 16;

                obj.objectNameRange.startPos = m.capturedStart(3);
                obj.objectNameRange.endPos   = m.capturedEnd(3);

                m_result.objects.append(obj);

                HighlightToken oht;
                oht.range = obj.objectNameRange;
                oht.kind  = HighlightKind::ObjectName;
                oht.text  = varName;
                m_result.highlightTokens.append(oht);

                muIdx++;
                break;
            }
        }
    }

    // 独立的 make_unique<ClassName>，无 unique_ptr 变量（如在 push_back 内部）
    QRegularExpression makeuniqueRe(
        R"(std::make_unique\s*<\s*(\w+)\s*>\s*\([^)]*\))");
    auto muit = makeuniqueRe.globalMatch(m_code);
    while (muit.hasNext()) {
        auto m = muit.next();
        QString objType = m.captured(1);
        if (kw.contains(objType)) continue;
        // 如果已被上方的完整 unique_ptr 模式捕获，跳过
        bool alreadyCaptured = false;
        for (const auto &o : m_result.objects) {
            if (o.className == objType && o.objectNameRange.startPos == m.capturedStart(1))
                { alreadyCaptured = true; break; }
        }
        if (alreadyCaptured) continue;
        for (const auto &ci : m_result.classes) {
            if (ci.name == objType) {
                ObjectInstance obj;
                obj.name = QStringLiteral("unique[%1]").arg(muIdx);
                obj.className = objType;
                // 独立的 make_unique 没有变量声明，ptrType 保持为空
                obj.allocType = AllocType::Heap;
                obj.size = ci.objectSize;
                obj.address = 0x8000 + (addrCounter - 0x1000);
                addrCounter += obj.size + 16;

                obj.objectNameRange.startPos = m.capturedStart(1);
                obj.objectNameRange.endPos   = m.capturedEnd(1);

                m_result.objects.append(obj);

                HighlightToken oht;
                oht.range = obj.objectNameRange;
                oht.kind  = HighlightKind::ObjectName;
                oht.text  = obj.name;
                m_result.highlightTokens.append(oht);

                muIdx++;
                break;
            }
        }
    }

    // unique_ptr<Type> varName(new Type(args))
    QRegularExpression uniqueCtorRe(
        R"(std::unique_ptr\s*<\s*(\w+)\s*>\s+(\w+)\s*\(\s*new\s+(\w+)\s*\([^)]*\)\s*\))");
    auto ucit = uniqueCtorRe.globalMatch(m_code);
    int ucidx = 0;
    while (ucit.hasNext()) {
        auto m = ucit.next();
        QString ptrType = m.captured(1);
        QString varName = m.captured(2);
        QString objType = m.captured(3);
        if (kw.contains(varName) || kw.contains(objType)) continue;
        for (const auto &ci : m_result.classes) {
            if (ci.name == objType) {
                ObjectInstance obj;
                obj.name = varName;
                obj.className = objType;
                obj.ptrType = ptrType;
                obj.allocType = AllocType::Heap;
                obj.size = ci.objectSize;
                obj.address = 0x8000 + (addrCounter - 0x1000);
                addrCounter += obj.size + 16;

                obj.objectNameRange.startPos = m.capturedStart(2);
                obj.objectNameRange.endPos   = m.capturedEnd(2);

                m_result.objects.append(obj);

                HighlightToken oht;
                oht.range = obj.objectNameRange;
                oht.kind  = HighlightKind::ObjectName;
                oht.text  = varName;
                m_result.highlightTokens.append(oht);

                ucidx++;
                break;
            }
        }
    }

    // vector<Type> vecName(N)
    QRegularExpression vecCountRe(
        R"((?:std::)?vector\s*<\s*(\w+)\s*>\s+(\w+)\s*\(\s*([^)]+?)\s*\)\s*;)");
    auto vcit = vecCountRe.globalMatch(m_code);
    while (vcit.hasNext()) {
        auto m = vcit.next();
        QString elemType = m.captured(1);
        QString vecName  = m.captured(2);
        QString sizeExpr = m.captured(3).trimmed();
        if (kw.contains(elemType) || kw.contains(vecName)) continue;
        for (const auto &ci : m_result.classes) {
            if (ci.name == elemType) {
                bool ok = false;
                int count = sizeExpr.toInt(&ok);
                if (ok) { if (count <= 0 || count > 100) break; }
                else { count = 1; }
                for (int i = 0; i < count; ++i) {
                    ObjectInstance obj;
                    obj.name = ok ? QStringLiteral("%1[%2]").arg(vecName).arg(i)
                                  : QStringLiteral("%1[...]").arg(vecName);
                    obj.className = elemType;
                    obj.allocType = AllocType::Heap;
                    obj.size = ci.objectSize;
                    obj.address = 0x8000 + (addrCounter - 0x1000);
                    addrCounter += obj.size + 16;
                    obj.objectNameRange.startPos = m.capturedStart(2);
                    obj.objectNameRange.endPos   = m.capturedEnd(2);
                    m_result.objects.append(obj);
                    HighlightToken oht;
                    oht.range = obj.objectNameRange;
                    oht.kind  = HighlightKind::ObjectName;
                    oht.text  = obj.name;
                    m_result.highlightTokens.append(oht);
                }
                break;
            }
        }
    }

    // 引用和指向已有对象的指针绑定
    QRegularExpression refBindRe(R"((\w+)\s*\&\s*(\w+)\s*=\s*(\w+))");
    auto rbit = refBindRe.globalMatch(m_code);
    while (rbit.hasNext()) {
        auto m = rbit.next();
        QString refType = m.captured(1);
        QString refName = m.captured(2);
        QString targetName = m.captured(3);
        if (kw.contains(refType) || kw.contains(refName) || kw.contains(targetName))
            continue;
        for (auto &obj : m_result.objects) {
            if (obj.name == targetName) {
                PtrRefViewer viewer;
                viewer.ptrName = refName;
                viewer.ptrType = refType;
                viewer.isReference = true;
                viewer.startPos = m.capturedStart();
                bool dup = false;
                for (const auto &v : obj.viewers)
                    if (v.ptrName == refName) { dup = true; break; }
                if (!dup) obj.viewers.append(viewer);
                break;
            }
        }
    }

    // Type *ptrName = &targetName
    QRegularExpression ptrBindRe(R"((\w+)\s*\*\s*(\w+)\s*=\s*\&\s*(\w+))");
    auto pbindIt = ptrBindRe.globalMatch(m_code);
    while (pbindIt.hasNext()) {
        auto m = pbindIt.next();
        QString ptrType = m.captured(1);
        QString ptrName = m.captured(2);
        QString targetName = m.captured(3);
        if (kw.contains(ptrType) || kw.contains(ptrName) || kw.contains(targetName))
            continue;
        for (auto &obj : m_result.objects) {
            if (obj.name == targetName) {
                PtrRefViewer viewer;
                viewer.ptrName = ptrName;
                viewer.ptrType = ptrType;
                viewer.isReference = false;
                viewer.startPos = m.capturedStart();
                bool dup = false;
                for (const auto &v : obj.viewers)
                    if (v.ptrName == ptrName) { dup = true; break; }
                if (!dup) obj.viewers.append(viewer);
                break;
            }
        }
    }
}



// 类型表方法的辅助函数
const ClassInfo* CppParser::findClass(const QString &name) const {
    for (const auto &ci : m_result.classes)
        if (ci.name == name) return &ci;
    return nullptr;
}

void CppParser::recordPolySite(const QString &baseType, const QString &derivedType,
                                const QString &mechanism, const QString &description,
                                int startPos, int endPos)
{
    // 按描述去重
    for (const auto &s : m_result.polySites)
        if (s.description == description) return;

    m_result.polymorphicDetected = true;
    if (m_result.basePtrType.isEmpty()) {
        m_result.basePtrType = baseType;
        m_result.derivedObjName = derivedType;
    }
    PolymorphicSite site;
    site.baseType    = baseType;
    site.derivedType = derivedType;
    site.mechanism   = mechanism;
    site.description = description;
    site.startPos    = startPos;
    site.endPos      = endPos;
    m_result.polySites.append(site);
}

void CppParser::resolveTypeTable() {
    // 迭代解析跨语句链
    bool changed = true;
    int maxPasses = 10;
    while (changed && maxPasses-- > 0) {
        changed = false;
        for (auto &entry : m_typeTable) {
            // 如果条目引用了另一个变量，继承其具体类型
            if (!entry.refTargetName.isEmpty()) {
                auto it = m_typeTable.find(entry.refTargetName);
                if (it != m_typeTable.end() && !it->concreteType.isEmpty()
                    && it->concreteType != entry.concreteType) {
                    entry.concreteType = it->concreteType;
                    changed = true;
                }
            }
            // 如果条目是指针/引用，且其声明类型与具体类型不同，
            // 通过已知对象解析具体类型
            if ((entry.isPointer || entry.isReference)
                && entry.declaredType != entry.concreteType
                && !entry.concreteType.isEmpty()) {
            }
        }
    }
}



// 填充变量类型推断表
void CppParser::buildTypeTable() {
    m_typeTable.clear();

    QStringList kw = {
        "if","while","for","switch","return","delete","int","float",
        "double","char","void","bool","long","short","unsigned","signed",
        "sizeof","typedef","using","namespace","class","struct","enum",
        "const","auto","static","extern","virtual","override","new",
        "final","register","volatile","template","typename","explicit",
        "friend","inline","noexcept","nullptr","thread_local","constexpr",
        "consteval","constinit","mutable","export","requires","concept",
        "public","private","protected","true","false"
    };

    // TypeName varName
    {
        QRegularExpression re(R"((\w+)\s+(\w+)\s*(?:\([^)]*\))?\s*;)");
        auto it = re.globalMatch(m_code);
        while (it.hasNext()) {
            auto m = it.next();
            QString typeName = m.captured(1);
            QString varName  = m.captured(2);
            if (kw.contains(typeName) || kw.contains(varName)) continue;
            // 仅在 typeName 是已知类时跟踪
            if (!findClass(typeName)) continue;
            VarTypeEntry entry;
            entry.varName      = varName;
            entry.declaredType = typeName;
            entry.concreteType = typeName;
            entry.fullDecl     = m.captured(0);
            entry.declPos      = m.capturedStart();
            entry.declEndPos   = m.capturedEnd();
            m_typeTable[varName] = entry;
        }
    }

    // 指针（new）
    {
        QRegularExpression re(
            R"((\w+)\s*\*\s*(\w+)\s*=\s*new\s+(\w+))");
        auto it = re.globalMatch(m_code);
        while (it.hasNext()) {
            auto m = it.next();
            QString ptrType = m.captured(1);
            QString ptrName = m.captured(2);
            QString objType = m.captured(3);
            if (kw.contains(ptrType) || kw.contains(ptrName)) continue;
            VarTypeEntry entry;
            entry.varName      = ptrName;
            entry.declaredType = ptrType;
            entry.concreteType = objType;
            entry.fullDecl     = m.captured(0);
            entry.isPointer    = true;
            entry.isHeapAlloc  = true;
            entry.declPos      = m.capturedStart();
            entry.declEndPos   = m.capturedEnd();
            m_typeTable[ptrName] = entry;
        }
    }

    // 指针（取地址）
    {
        QRegularExpression re(R"((\w+)\s*\*\s*(\w+)\s*=\s*\&\s*(\w+))");
        auto it = re.globalMatch(m_code);
        while (it.hasNext()) {
            auto m = it.next();
            QString ptrType    = m.captured(1);
            QString ptrName    = m.captured(2);
            QString targetName = m.captured(3);
            if (kw.contains(ptrType) || kw.contains(ptrName) || kw.contains(targetName))
                continue;
            VarTypeEntry entry;
            entry.varName       = ptrName;
            entry.declaredType  = ptrType;
            entry.concreteType  = ptrType; // 将在 resolveTypeTable 中解析
            entry.fullDecl      = m.captured(0);
            entry.isPointer     = true;
            entry.refTargetName = targetName;
            entry.declPos       = m.capturedStart();
            entry.declEndPos    = m.capturedEnd();
            m_typeTable[ptrName] = entry;
        }
    }

    // 引用绑定
    {
        QRegularExpression re(R"((\w+)\s*\&\s*(\w+)\s*=\s*(\w+))");
        auto it = re.globalMatch(m_code);
        while (it.hasNext()) {
            auto m = it.next();
            QString refType    = m.captured(1);
            QString refName    = m.captured(2);
            QString targetName = m.captured(3);
            if (kw.contains(refType) || kw.contains(refName) || kw.contains(targetName))
                continue;
            // 如果目标是已知类名则跳过（如 Animal &ref = Dog）
            if (findClass(targetName)) continue;
            VarTypeEntry entry;
            entry.varName       = refName;
            entry.declaredType  = refType;
            entry.concreteType  = refType; // 将被解析
            entry.fullDecl      = m.captured(0);
            entry.isReference   = true;
            entry.refTargetName = targetName;
            entry.declPos       = m.capturedStart();
            entry.declEndPos    = m.capturedEnd();
            m_typeTable[refName] = entry;
        }
    }

    // unique_ptr<Type> v = make_unique<Derived>
    {
        QRegularExpression re(
            R"(std::unique_ptr\s*<\s*(\w+)\s*>\s+(\w+)\s*=\s*std::make_unique\s*<\s*(\w+)\s*>)");
        auto it = re.globalMatch(m_code);
        while (it.hasNext()) {
            auto m = it.next();
            QString ptrType    = m.captured(1);
            QString varName    = m.captured(2);
            QString derivedType = m.captured(3);
            if (kw.contains(varName)) continue;
            VarTypeEntry entry;
            entry.varName      = varName;
            entry.declaredType = ptrType;
            entry.concreteType = derivedType;
            entry.fullDecl     = m.captured(0);
            entry.isPointer    = true;
            entry.isUniquePtr  = true;
            entry.isHeapAlloc  = true;
            entry.declPos      = m.capturedStart();
            entry.declEndPos   = m.capturedEnd();
            m_typeTable[varName] = entry;
        }
    }

    // unique_ptr<Type> varName(new Derived)
    {
        QRegularExpression re(
            R"(std::unique_ptr\s*<\s*(\w+)\s*>\s+(\w+)\s*\(\s*new\s+(\w+))");
        auto it = re.globalMatch(m_code);
        while (it.hasNext()) {
            auto m = it.next();
            QString ptrType     = m.captured(1);
            QString varName     = m.captured(2);
            QString derivedType = m.captured(3);
            if (kw.contains(varName)) continue;
            VarTypeEntry entry;
            entry.varName      = varName;
            entry.declaredType = ptrType;
            entry.concreteType = derivedType;
            entry.fullDecl     = m.captured(0);
            entry.isPointer    = true;
            entry.isUniquePtr  = true;
            entry.isHeapAlloc  = true;
            entry.declPos      = m.capturedStart();
            entry.declEndPos   = m.capturedEnd();
            m_typeTable[varName] = entry;
        }
    }

    // auto推导
    {
        QRegularExpression re(
            R"(auto\s*(\*|\&)?\s*(\w+)\s*=\s*(\w+))");
        auto it = re.globalMatch(m_code);
        while (it.hasNext()) {
            auto m = it.next();
            QString ptrOrRef = m.captured(1); // "*", "&", 或空
            QString varName  = m.captured(2);
            QString rhsVar   = m.captured(3);
            if (kw.contains(varName) || kw.contains(rhsVar)) continue;
            VarTypeEntry entry;
            entry.varName       = varName;
            entry.fullDecl      = m.captured(0);
            entry.isPointer     = (ptrOrRef == "*");
            entry.isReference   = (ptrOrRef == "&");
            entry.refTargetName = rhsVar;
            entry.declPos       = m.capturedStart();
            entry.declEndPos    = m.capturedEnd();
            m_typeTable[varName] = entry;
        }
    }

    // vector<Type*> name
    {
        QRegularExpression re(
            R"((?:std::)?vector\s*<\s*(\w+)\s*\*\s*>\s+(\w+)\s*)");
        auto it = re.globalMatch(m_code);
        while (it.hasNext()) {
            auto m = it.next();
            QString elemType = m.captured(1);
            QString varName  = m.captured(2);
            if (kw.contains(elemType) || kw.contains(varName)) continue;
            VarTypeEntry entry;
            entry.varName          = varName;
            entry.declaredType     = "vector";
            entry.concreteType     = "vector";
            entry.fullDecl         = m.captured(0);
            entry.isContainer      = true;
            entry.containerElemType = elemType;
            entry.declPos          = m.capturedStart();
            entry.declEndPos       = m.capturedEnd();
            m_typeTable[varName] = entry;
        }
    }

    // vector<unique_ptr<Type>> name
    {
        QRegularExpression re(
            R"((?:std::)?vector\s*<\s*std::unique_ptr\s*<\s*(\w+)\s*>\s*>\s+(\w+)\s*)");
        auto it = re.globalMatch(m_code);
        while (it.hasNext()) {
            auto m = it.next();
            QString elemType = m.captured(1);
            QString varName  = m.captured(2);
            if (kw.contains(elemType) || kw.contains(varName)) continue;
            VarTypeEntry entry;
            entry.varName          = varName;
            entry.declaredType     = "vector";
            entry.concreteType     = "vector";
            entry.fullDecl         = m.captured(0);
            entry.isContainer      = true;
            entry.containerElemType = elemType;
            entry.declPos          = m.capturedStart();
            entry.declEndPos       = m.capturedEnd();
            m_typeTable[varName] = entry;
        }
    }

    // map<K, V*> name
    {
        QRegularExpression re(
            R"((?:std::)?map\s*<\s*\w+\s*,\s*(\w+)\s*\*\s*>\s+(\w+)\s*)");
        auto it = re.globalMatch(m_code);
        while (it.hasNext()) {
            auto m = it.next();
            QString elemType = m.captured(1);
            QString varName  = m.captured(2);
            if (kw.contains(elemType) || kw.contains(varName)) continue;
            VarTypeEntry entry;
            entry.varName          = varName;
            entry.declaredType     = "map";
            entry.concreteType     = "map";
            entry.fullDecl         = m.captured(0);
            entry.isContainer      = true;
            entry.containerElemType = elemType;
            entry.declPos          = m.capturedStart();
            entry.declEndPos       = m.capturedEnd();
            m_typeTable[varName] = entry;
        }
    }

    // C风格数组
    {
        QRegularExpression re(R"((\w+)\s+(\w+)\s*\[\s*([^\]]+?)\s*\]\s*;)");
        auto it = re.globalMatch(m_code);
        while (it.hasNext()) {
            auto m = it.next();
            QString typeName = m.captured(1);
            QString arrName  = m.captured(2);
            if (kw.contains(typeName) || kw.contains(arrName)) continue;
            if (!findClass(typeName)) continue;
            VarTypeEntry entry;
            entry.varName      = arrName;
            entry.declaredType = typeName;
            entry.concreteType = typeName;
            entry.fullDecl     = m.captured(0);
            entry.isContainer  = true;
            entry.containerElemType = typeName;
            entry.declPos      = m.capturedStart();
            entry.declEndPos   = m.capturedEnd();
            m_typeTable[arrName] = entry;
        }
    }

    // push_back
    {
        static int pbIdx = 0;

        // push_back(new Derived())
        QRegularExpression reNew(
            R"((\w+)\.push_back\s*\(\s*new\s+(\w+)\s*\([^)]*\)\s*\))");
        auto itNew = reNew.globalMatch(m_code);
        while (itNew.hasNext()) {
            auto m = itNew.next();
            QString containerName = m.captured(1);
            QString derivedType   = m.captured(2);
            if (kw.contains(derivedType)) continue;
            auto cit = m_typeTable.find(containerName);
            if (cit != m_typeTable.end() && cit->isContainer) {
                VarTypeEntry pushEntry;
                pushEntry.varName      = containerName + "_elem";
                pushEntry.declaredType = cit->containerElemType;
                pushEntry.concreteType = derivedType;
                pushEntry.isPointer    = true;
                pushEntry.isHeapAlloc  = true;
                pushEntry.declPos      = m.capturedStart();
                pushEntry.declEndPos   = m.capturedEnd();
                m_typeTable[QString("__push_%1").arg(pbIdx++)] = pushEntry;
            }
        }

        // push_back(std::make_unique<Derived>())
        QRegularExpression reMU(
            R"((\w+)\.push_back\s*\(\s*std::make_unique\s*<\s*(\w+)\s*>\s*\([^)]*\)\s*\))");
        auto itMU = reMU.globalMatch(m_code);
        while (itMU.hasNext()) {
            auto m = itMU.next();
            QString containerName = m.captured(1);
            QString derivedType   = m.captured(2);
            if (kw.contains(derivedType)) continue;
            auto cit = m_typeTable.find(containerName);
            if (cit != m_typeTable.end() && cit->isContainer) {
                VarTypeEntry pushEntry;
                pushEntry.varName      = containerName + "_elem";
                pushEntry.declaredType = cit->containerElemType;
                pushEntry.concreteType = derivedType;
                pushEntry.isPointer    = true;
                pushEntry.isHeapAlloc  = true;
                pushEntry.declPos      = m.capturedStart();
                pushEntry.declEndPos   = m.capturedEnd();
                m_typeTable[QString("__push_%1").arg(pbIdx++)] = pushEntry;
            }
        }
    }

    // map[key] = new Derived
    {
        // 遍历所有 map 容器并查找赋值
        for (auto it = m_typeTable.begin(); it != m_typeTable.end(); ++it) {
            const auto &entry = it.value();
            if (!entry.isContainer || entry.declaredType != "map") continue;
            QRegularExpression re(
                QString(R"(%1\s*\[[^\]]*\]\s*=\s*new\s+(\w+)\s*\([^)]*\))")
                    .arg(entry.varName));
            auto mit = re.globalMatch(m_code);
            while (mit.hasNext()) {
                auto m = mit.next();
                QString derivedType = m.captured(1);
                if (kw.contains(derivedType)) continue;
                VarTypeEntry pushEntry;
                pushEntry.varName      = entry.varName + "_elem";
                pushEntry.declaredType = entry.containerElemType;
                pushEntry.concreteType = derivedType;
                pushEntry.isPointer    = true;
                pushEntry.isHeapAlloc  = true;
                pushEntry.declPos      = m.capturedStart();
                pushEntry.declEndPos   = m.capturedEnd();
                static int maIdx = 0;
                m_typeTable[QString("__map_%1").arg(maIdx++)] = pushEntry;
            }
        }
    }

    // 解析
    resolveTypeTable();
}



// 统一多态检测
void CppParser::detectPolymorphism() {
    // 基于类型表的多态检测
    for (auto it = m_typeTable.begin(); it != m_typeTable.end(); ++it) {
        const auto &entry = it.value();

        // 跳过声明类型和具体类型不完整的条目
        if (entry.declaredType.isEmpty() || entry.concreteType.isEmpty())
            continue;
        // 跳过类型相同的条目
        if (entry.declaredType == entry.concreteType)
            continue;

        const ClassInfo *baseCi = findClass(entry.declaredType);
        if (!baseCi || !baseCi->hasVirtual) continue;

        const ClassInfo *derivedCi = findClass(entry.concreteType);
        if (!derivedCi) continue;

        if (!derivesFrom(*derivedCi, entry.declaredType)) continue;

        // 确定机制和描述
        if (entry.isReference) {
            QString desc = entry.fullDecl.isEmpty()
                ? QString("%1 &%2 = ...").arg(entry.declaredType, entry.varName)
                : entry.fullDecl.trimmed();
            if (desc.endsWith(';')) desc.chop(1);
            recordPolySite(entry.declaredType, entry.concreteType,
                           "reference", desc,
                           entry.declPos, entry.declEndPos);
        } else if (entry.isPointer && entry.isHeapAlloc) {
            QString desc;
            if (entry.isUniquePtr)
                desc = QString("unique_ptr<%1> %2 = make_unique<%3>()")
                    .arg(entry.declaredType, entry.varName, entry.concreteType);
            else
                desc = QString("%1 *%2 = new %3()")
                    .arg(entry.declaredType, entry.varName, entry.concreteType);
            recordPolySite(entry.declaredType, entry.concreteType,
                           "ptr-assign", desc,
                           entry.declPos, entry.declEndPos);
        } else if (entry.isPointer) {
            QString desc = entry.fullDecl.isEmpty()
                ? QString("%1 *%2 = ...").arg(entry.declaredType, entry.varName)
                : entry.fullDecl.trimmed();
            if (desc.endsWith(';')) desc.chop(1);
            recordPolySite(entry.declaredType, entry.concreteType,
                           "ptr-assign",
                           QString("%1 [向上转型]").arg(desc),
                           entry.declPos, entry.declEndPos);
        }
    }

    // 容器 push_back / map 赋值的多态条目
    for (auto it = m_typeTable.begin(); it != m_typeTable.end(); ++it) {
        if (!it.key().startsWith("__push_") && !it.key().startsWith("__map_")) continue;
        const auto &entry = it.value();
        if (entry.declaredType == entry.concreteType) continue;
        const ClassInfo *baseCi = findClass(entry.declaredType);
        if (!baseCi || !baseCi->hasVirtual) continue;
        const ClassInfo *derivedCi = findClass(entry.concreteType);
        if (!derivedCi) continue;
        if (!derivesFrom(*derivedCi, entry.declaredType)) continue;

        // 查找被推入的容器变量
        QString desc = QString("push_back(new %1())").arg(entry.concreteType);
        recordPolySite(entry.declaredType, entry.concreteType,
                       "container", desc,
                       entry.declPos, entry.declEndPos);
    }

    // 动态分发
    {
        QRegularExpression dispatchRe(R"(->\s*(\w+)\s*\()");
        auto dit = dispatchRe.globalMatch(m_code);
        QSet<QString> recordedDispatches;
        while (dit.hasNext()) {
            auto m = dit.next();
            QString funcName = m.captured(1);
            int callPos = m.capturedStart();

            QString baseType;
            for (const auto &ci : m_result.classes) {
                for (const auto &vf : ci.virtualFuncs) {
                    if (vf.name == funcName && !vf.isDestructor) {
                        baseType = ci.name;
                        break;
                    }
                }
                if (!baseType.isEmpty()) break;
            }
            if (baseType.isEmpty()) continue;

            QString dedupKey = QString("%1_%2").arg(funcName).arg(callPos);
            if (recordedDispatches.contains(dedupKey)) continue;
            recordedDispatches.insert(dedupKey);

            QString context;
            int contextStart = qMax(0, callPos - 80);
            QString snippet = m_code.mid(contextStart,
                                         callPos - contextStart + 20).trimmed();
            QRegularExpression preArrow(
                R"((\w+(?:\[[^\]]*\])?(?:\.\w+(?:\[[^\]]*\])?)*)\s*->\s*$)");
            auto paMatch = preArrow.match(snippet);
            if (paMatch.hasMatch())
                context = paMatch.captured(1);
            else
                context = "ptr";

            recordPolySite(baseType, "(runtime)", "dynamic-dispatch",
                QString("%1->%2() [动态分发]").arg(context, funcName),
                callPos, m.capturedEnd());
        }
    }

    // 容器循环分发
    {
        for (auto it = m_typeTable.begin(); it != m_typeTable.end(); ++it) {
            const auto &entry = it.value();
            if (!entry.isContainer || entry.containerElemType.isEmpty()) continue;

            const ClassInfo *elemCi = findClass(entry.containerElemType);
            if (!elemCi || !elemCi->hasVirtual) continue;

            QRegularExpression rangeForRe(
                QString(R"(for\s*\(\s*(?:auto|const\s+auto)\s*\*?\s*(\w*)\s*:\s*%1\s*\)\s*\{)")
                    .arg(entry.varName));
            auto rit = rangeForRe.globalMatch(m_code);
            while (rit.hasNext()) {
                auto m = rit.next();
                int bodyStart = m.capturedEnd();
                int depth = 1;
                int bodyEnd = bodyStart;
                while (bodyEnd < m_code.size() && depth > 0) {
                    if (m_code[bodyEnd] == '{') depth++;
                    else if (m_code[bodyEnd] == '}') depth--;
                    bodyEnd++;
                }
                QString loopBody = m_code.mid(bodyStart, bodyEnd - bodyStart - 1);

                QString elemVar = m.captured(1);
                if (elemVar.isEmpty()) elemVar = "ptr";

                QRegularExpression callRe(
                    QString(R"(%1\s*->\s*(\w+)\s*\([^)]*\))").arg(elemVar));
                auto cit = callRe.globalMatch(loopBody);
                while (cit.hasNext()) {
                    auto cm = cit.next();
                    QString calledFunc = cm.captured(1);
                    for (const auto &vf : elemCi->virtualFuncs) {
                        if (vf.name == calledFunc) {
                            recordPolySite(entry.containerElemType, "(runtime)",
                                "loop",
                                QString("for(%1 : %2) { %1->%3() }")
                                    .arg(elemVar, entry.varName, calledFunc),
                                m.capturedStart(), bodyEnd);
                        }
                    }
                }
            }
        }
    }
}


// 工具函数
QString CppParser::extractClassName(const QString &head) {
    QRegularExpression re(R"((?:class|struct)\s+(\w+))");
    auto match = re.match(head);
    return match.hasMatch() ? match.captured(1) : QString{};
}


// 步骤提取
void CppParser::extractExecutionSteps() {
    // 定位main()函数
    QRegularExpression mainRe(R"(int\s+main\s*\([^)]*\)\s*\{)");
    auto mainMatch = mainRe.match(m_code);
    if (!mainMatch.hasMatch())
        return;

    int openBrace = mainMatch.capturedEnd() - 1; // '{' 的位置
    int braceDepth = 1;
    int closeBrace = openBrace + 1;
    while (closeBrace < m_code.size() && braceDepth > 0) {
        if (m_code[closeBrace] == '{')
            braceDepth++;
        else if (m_code[closeBrace] == '}')
            braceDepth--;
        closeBrace++;
    }

    int bodyStart = openBrace + 1;                          // main 函数体内的第一个字符
    int bodyLen = closeBrace - openBrace - 2;               // 排除外层 { }
    if (bodyLen <= 0)
        return;
    QString body = m_code.mid(bodyStart, bodyLen);

    QVector<QPair<int, int>> stmtRanges;

    int i = 0;
    while (i < body.size()) {
        while (i < body.size() && body[i].isSpace())
            i++;
        if (i >= body.size())
            break;

        int start = i;

        bool isFor = (body.mid(i, 3) == "for" && (i + 3 >= body.size() || !body[i + 3].isLetterOrNumber()));
        bool isWhile = (body.mid(i, 5) == "while" && (i + 5 >= body.size() || !body[i + 5].isLetterOrNumber()));
        bool isIf = (body.mid(i, 2) == "if" && (i + 2 >= body.size() || !body[i + 2].isLetterOrNumber()));

        if (isFor || isWhile || isIf) {
            // 跳过关键字
            while (i < body.size() && body[i].isLetterOrNumber())
                i++;
            // 匹配括号
            int parenDepth = 0;
            while (i < body.size()) {
                if (body[i] == '(') {
                    parenDepth++;
                } else if (body[i] == ')') {
                    parenDepth--;
                    if (parenDepth == 0) {
                        i++;
                        break;
                    }
                }
                i++;
            }
            // 跳过空白字符
            while (i < body.size() && body[i].isSpace())
                i++;
            // 匹配函数体
            if (i < body.size() && body[i] == '{') {
                int bd = 1;
                i++;
                while (i < body.size() && bd > 0) {
                    if (body[i] == '{')
                        bd++;
                    else if (body[i] == '}')
                        bd--;
                    i++;
                }
            } else {
                // 单条语句读取
                while (i < body.size() && body[i] != ';')
                    i++;
                if (i < body.size() && body[i] == ';')
                    i++;
            }
            stmtRanges.append(qMakePair(start, i));
        } else {
            // 普通语句：读取直到括号深度为 0 时的;
            int parenDepth = 0;
            while (i < body.size() && !(body[i] == ';' && parenDepth == 0)) {
                if (body[i] == '(')
                    parenDepth++;
                else if (body[i] == ')')
                    parenDepth--;
                else if (body[i] == '"') {
                    i++;
                    while (i < body.size() && body[i] != '"')
                        i++;
                }
                i++;
            }
            if (i < body.size() && body[i] == ';')
                i++;
            stmtRanges.append(qMakePair(start, i));
        }
    }

    // 用于过滤标识符的 C++ 关键字
    QStringList cppKeywords = {
        "int", "float", "double", "char", "void", "bool", "long", "short",
        "unsigned", "signed", "auto", "const", "static", "extern", "virtual",
        "override", "new", "delete", "return", "if", "else", "for", "while",
        "do", "switch", "case", "break", "continue", "goto", "sizeof",
        "typedef", "using", "namespace", "class", "struct", "enum", "template",
        "typename", "explicit", "friend", "inline", "noexcept", "nullptr",
        "thread_local", "constexpr", "consteval", "constinit", "mutable",
        "export", "requires", "concept", "true", "false", "public", "private",
        "protected"
    };

    auto classInfoByName = [this](const QString &name) -> const ClassInfo* {
        for (const auto &ci : m_result.classes) {
            if (ci.name == name)
                return &ci;
        }
        return nullptr;
    };

    auto derivesFrom = [this](const QString &derived, const QString &base) -> bool {
        if (derived == base || derived.isEmpty() || base.isEmpty())
            return false;
        QStringList stack;
        QSet<QString> visited;
        stack.append(derived);
        while (!stack.isEmpty()) {
            QString cur = stack.takeLast();
            if (visited.contains(cur)) continue;
            visited.insert(cur);
            for (const auto &ci : m_result.classes) {
                if (ci.name != cur) continue;
                for (const auto &bi : ci.baseClasses) {
                    if (bi.baseName == base)
                        return true;
                    stack.append(bi.baseName);
                }
                break;
            }
        }
        return false;
    };

    auto hasVirtualDestructor = [&classInfoByName](const QString &className) -> bool {
        const ClassInfo *ci = classInfoByName(className);
        if (!ci) return false;
        for (const auto &vf : ci->virtualFuncs) {
            if (vf.isDestructor)
                return true;
        }
        return false;
    };

    QVector<PolymorphicSite> accumulatedPolySites;
    int stepIndex = 0;

    for (const auto &range : stmtRanges) {
        int stmtStartInBody = range.first;
        int stmtEndInBody   = range.second;
        QString stmt        = body.mid(stmtStartInBody, stmtEndInBody - stmtStartInBody).trimmed();
        if (stmt.isEmpty())
            continue;

        int stmtStartInCode = bodyStart + stmtStartInBody;
        int stmtEndInCode   = bodyStart + stmtEndInBody;

        // 行号
        int lineNumber = 0;
        for (int p = 0; p < qMin(stmtStartInCode, m_code.size()); ++p) {
            if (m_code[p] == '\n')
                lineNumber++;
        }

        // 代码片段（压缩）
        QString codeSnippet = stmt;
        codeSnippet.replace(QRegularExpression(R"(\s+)"), " ");
        if (codeSnippet.length() > 120)
            codeSnippet = codeSnippet.left(117) + "...";

        ExecutionStep step;
        step.stepIndex  = stepIndex++;
        step.lineNumber = lineNumber;
        step.codeSnippet = codeSnippet;
        step.stmtEndPos = stmtEndInCode;

        // 活跃对象和新创建的对象
        QStringList activeObjectNames;
        QStringList newlyCreatedObjects;
        for (const auto &obj : m_result.objects) {
            if (obj.objectNameRange.startPos > 0 && obj.objectNameRange.startPos < stmtEndInCode) {
                activeObjectNames.append(obj.name);
                if (obj.objectNameRange.startPos >= stmtStartInCode && obj.objectNameRange.startPos < stmtEndInCode)
                    newlyCreatedObjects.append(obj.name);
            }
        }
        // delete
        if (stmt.startsWith("delete")) {
            QRegularExpression delRe(R"(delete\s+(\w+)\s*;?)");
            auto dm = delRe.match(stmt);
            if (dm.hasMatch()) {
                QString deletedPtr = dm.captured(1);
                for (const auto &obj : m_result.objects) {
                    if (obj.name == deletedPtr && obj.allocType == AllocType::Heap) {
                        activeObjectNames.removeAll(obj.name);
                        break;
                    }
                }
            }
        }

        step.activeObjectNames    = activeObjectNames;
        step.newlyCreatedObjects  = newlyCreatedObjects;

        // 描述生成
        QString description;

        // 从派生类对象赋值/拷贝构造基类对象
        if (description.isEmpty()) {
            QRegularExpression sliceAssignRe(R"(^\s*(\w+)\s+(\w+)\s*=\s*(\w+)\s*;?\s*$)");
            QRegularExpression sliceCtorRe(R"(^\s*(\w+)\s+(\w+)\s*\(\s*(\w+)\s*\)\s*;?\s*$)");
            auto sm = sliceAssignRe.match(stmt);
            if (!sm.hasMatch())
                sm = sliceCtorRe.match(stmt);
            if (sm.hasMatch()) {
                QString dstType = sm.captured(1);
                QString dstName = sm.captured(2);
                QString srcName = sm.captured(3);
                for (const auto &srcObj : m_result.objects) {
                    if (srcObj.name == srcName && derivesFrom(srcObj.className, dstType)) {
                        description = QString("对象切片风险：将 %1 对象 %2 复制为基类 %3 对象 %4，派生类字段与动态类型信息在该副本中被截断")
                            .arg(srcObj.className, srcName, dstType, dstName);
                        break;
                    }
                }
            }
        }

        // 栈分配
        if (description.isEmpty()) {
            QRegularExpression stackRe(R"((\w+)\s+(\w+)\s*(?:\([^)]*\))?\s*;)");
            auto m = stackRe.match(stmt);
            if (m.hasMatch()) {
                QString typeName = m.captured(1);
                QString varName  = m.captured(2);
                bool knownClass = false;
                for (const auto &ci : m_result.classes) {
                    if (ci.name == typeName) { knownClass = true; break; }
                }
                if (knownClass && !cppKeywords.contains(typeName))
                    description = QString("创建 %1 对象 %2 在栈上").arg(typeName, varName);
            }
        }

        // 堆分配
        if (description.isEmpty()) {
            QRegularExpression heapRe(R"((\w+)\s*\*\s*(\w+)\s*=\s*new\s+(\w+))");
            auto m = heapRe.match(stmt);
            if (m.hasMatch()) {
                QString ptrType = m.captured(1);
                QString ptrName = m.captured(2);
                QString objType = m.captured(3);
                description = QString("在堆上分配 %1 对象，通过 %2* %3 引用")
                                  .arg(objType, ptrType, ptrName);
            }
        }

        // push_back 到容器
        if (description.isEmpty() && stmt.contains(".push_back(")) {
            QRegularExpression pbRe(R"pb((\w+)\.push_back\s*\(\s*(?:new\s+(\w+))?)pb");
            auto m = pbRe.match(stmt);
            if (m.hasMatch()) {
                QString containerName = m.captured(1);
                QString objType = m.captured(2);
                if (!objType.isEmpty())
                    description = QString("将 %1 对象添加到容器 %2").arg(objType, containerName);
                else
                    description = QString("将对象添加到容器 %1").arg(containerName);
            }
        }

        // make_unique<Class>(...)
        if (description.isEmpty()) {
            QRegularExpression muRe(R"(make_unique\s*<\s*(\w+)\s*>)");
            auto m = muRe.match(stmt);
            if (m.hasMatch()) {
                QString objType = m.captured(1);
                description = QString("通过 make_unique 创建 %1 对象").arg(objType);
            }
        }

        // 循环
        if (description.isEmpty()) {
            if (stmt.startsWith("for") || stmt.startsWith("while")) {
                // 搜索循环体中的虚函数调用
                QRegularExpression vcallInLoop(R"(->\s*(\w+)\s*\()");
                QStringList virtualCalls;
                auto vcit = vcallInLoop.globalMatch(stmt);
                while (vcit.hasNext()) {
                    auto vm = vcit.next();
                    QString fname = vm.captured(1);
                    bool isVirt = false;
                    for (const auto &ci : m_result.classes) {
                        for (const auto &vf : ci.virtualFuncs) {
                            if (vf.name == fname) { isVirt = true; break; }
                        }
                        if (isVirt) break;
                    }
                    if (isVirt && !virtualCalls.contains(fname))
                        virtualCalls.append(fname);
                }
                if (!virtualCalls.isEmpty()) {
                    QStringList top3 = virtualCalls.mid(0, 3);
                    description = QString("循环 (含多态调用: %1%2)")
                        .arg(top3.join(", "))
                        .arg(virtualCalls.size() > 3 ? "..." : "");
                } else {
                    description = "进入循环";
                }
            }
        }

        // return
        if (description.isEmpty()) {
            if (stmt.startsWith("return"))
                description = "函数返回";
        }

        // delete
        if (description.isEmpty()) {
            QRegularExpression delRe(R"(delete\s+(\w+)\s*;?)");
            auto dm = delRe.match(stmt);
            if (dm.hasMatch()) {
                QString deletedPtr = dm.captured(1);
                QString ptrType;
                QString objType;
                for (const auto &obj : m_result.objects) {
                    if (obj.name == deletedPtr && obj.allocType == AllocType::Heap) {
                        ptrType = obj.ptrType;
                        objType = obj.className;
                        break;
                    }
                }
                if (!ptrType.isEmpty() && derivesFrom(objType, ptrType) && !hasVirtualDestructor(ptrType)) {
                    description = QString("释放堆内存 %1；警告：通过无虚析构函数的基类 %2* 删除动态类型 %3，派生类析构可能被跳过")
                        .arg(deletedPtr, ptrType, objType);
                } else {
                    description = QString("释放堆内存 %1").arg(deletedPtr);
                }
            }
        }

        // 多态虚函数调用
        if (description.isEmpty()) {
            QRegularExpression vcallRe(R"(->\s*(\w+)\s*\()");
            auto m = vcallRe.match(stmt);
            if (m.hasMatch()) {
                QString funcName = m.captured(1);
                // 检查此函数是否确实在任何类中是虚函数
                bool isVirtual = false;
                for (const auto &ci : m_result.classes) {
                    for (const auto &vf : ci.virtualFuncs) {
                        if (vf.name == funcName) { isVirtual = true; break; }
                    }
                    if (isVirtual) break;
                }
                if (isVirtual)
                    description = QString("多态虚函数调用: %1").arg(funcName);
                else
                    description = QString("指针调用: %1").arg(funcName);
            }
        }

        // 8) 成员函数调用
        if (description.isEmpty()) {
            QRegularExpression mcallRe(R"((\w+)\.(\w+)\s*\()");
            auto m = mcallRe.match(stmt);
            if (m.hasMatch()) {
                QString funcName = m.captured(2);
                description = QString("调用成员函数 %1").arg(funcName);
            }
        }

        // 9) 默认回退
        if (description.isEmpty()) {
            QString snippet = codeSnippet;
            if (snippet.length() > 50)
                snippet = snippet.left(47) + "...";
            description = QString("执行: %1").arg(snippet);
        }

        step.description = description;


        for (const auto &site : m_result.polySites) {
            if (site.startPos > 0 &&
                site.startPos >= stmtStartInCode &&
                site.startPos < stmtEndInCode) {
                bool already = false;
                for (const auto &as : accumulatedPolySites) {
                    if (as.description == site.description) { already = true; break; }
                }
                if (!already)
                    accumulatedPolySites.append(site);
            }
        }
        step.polySites = accumulatedPolySites;

        m_result.executionTrace.steps.append(step);
    }
}
