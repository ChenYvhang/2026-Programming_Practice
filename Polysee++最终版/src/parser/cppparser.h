#pragma once
#include "model/parseddata.h"
#include <QString>
#include <QMap>

class CppParser {
public:
    ParseResult parse(const QString &code);
    static QString stripComments(const QString &code);

private:
    QString m_code;
    ParseResult m_result;
    QMap<QString, VarTypeEntry> m_typeTable;

    void extractClasses();
    void extractObjects();
    void buildTypeTable();
    void detectPolymorphism();
    void computeLayouts();
    void extractExecutionSteps();

    QVector<VirtualFunc> extractVirtualFuncs(const QString &body,
                                              const QString &className,
                                              int bodyOffset);
    QVector<NonVirtualFunc> extractNonVirtualFuncs(const QString &body,
                                                     const QString &className);
    QVector<MemberVar> extractMemberVars(const QString &body);
    QVector<InheritanceInfo> parseBaseClause(const QString &clause);
    QString extractClassName(const QString &head);
    void computeAlignment(ClassInfo &ci);

    // 检查派生类是否继承自基类
    bool derivesFrom(const ClassInfo &derived, const QString &baseName) const;

    // 类型表辅助函数
    const ClassInfo* findClass(const QString &name) const;
    void recordPolySite(const QString &baseType, const QString &derivedType,
                        const QString &mechanism, const QString &description,
                        int startPos, int endPos);
    void resolveTypeTable();

    static int estimateTypeSize(const QString &type);
    static int estimateAlignment(const QString &type);

    static constexpr int PTR_SIZE = 8;
};
