#pragma once
#include <QString>
#include <QStringList>
#include <QVector>

enum class AccessSpec { Public, Protected, Private }; // 继承和成员访问的访问说明符

// 高亮已解析标记的代码位置范围
struct CodeRange {
    int startPos = 0;   // 源代码中的字符位置
    int endPos = 0;     // 源代码中的字符位置
    int line = 0;       // 从0开始的行号
    bool isValid() const { return startPos >= 0 && endPos > startPos; }
};

// 单个继承关系
struct InheritanceInfo {
    QString baseName;
    AccessSpec access = AccessSpec::Public;
    bool isVirtual = false;
};

// 增强的虚函数描述符
struct VirtualFunc {
    QString name;
    QString signature;
    QString className;
    bool isOverride = false;
    bool isPure = false;
    bool isFinal = false;
    bool isDestructor = false;
    int vtableIndex = 0;
};

// 非虚成员函数
struct NonVirtualFunc {
    QString name;
    QString signature;
    QString className;
};

// 带对齐元数据的成员变量
struct MemberVar {
    QString type;
    QString name;
    int offset = 0;
    int size = 0;
    int alignment = 0;
};

// 虚表中的一条条目
struct VTableEntry {
    int index = 0;
    QString funcName;
    QString className;
    bool isThunk = false;
    int thunkOffset = 0;
};

// 一个虚表组
struct VTableLayout {
    QString ownerClass;
    QString introClass;
    int vptrOffset = 0;
    QVector<VTableEntry> entries;
};

// 多态检测
struct VarTypeEntry {
    QString varName;
    QString declaredType;   // 静态类型
    QString concreteType;   // 运行时类型
    QString fullDecl;
    bool isPointer    = false;
    bool isReference  = false;
    bool isUniquePtr  = false;
    bool isContainer  = false;
    QString containerElemType; // vector<X*> 的元素类型
    QString refTargetName;     // &v或*p = &v的目标变量
    int declPos    = 0;
    int declEndPos = 0;
    bool isHeapAlloc = false;
};

// 解析后的完整类
struct ClassInfo {
    QString name;
    bool isStruct = false;
    QVector<InheritanceInfo> baseClasses;
    QVector<VirtualFunc> virtualFuncs;
    QVector<NonVirtualFunc> nonVirtualFuncs;
    QVector<MemberVar> memberVars;
    QVector<VTableLayout> vtables;
    int objectSize = 0;
    int alignment = 0;
    bool hasVirtual = false;
    bool hasVirtualBase = false;
    bool hasOwnVptr = false;
    bool isFinal = false;
    CodeRange classKeywordRange;    // 识别class或struct
    CodeRange classNameRange;   // 类名标识符的位置
};

enum class AllocType { Stack, Heap };

// 通过基类型查看对象的指针或引用
struct PtrRefViewer {
    QString ptrName;   // 指针/引用的变量名
    QString ptrType;   // 声明类型
    bool isReference = false;  // 是否是引用
    int startPos = 0;  // 被创建时的源码位置
};

struct ObjectInstance {
    QString name;
    QString className;
    QString ptrType;  // 主指针类型
    AllocType allocType = AllocType::Stack;
    int size = 0;
    int address = 0;
    QVector<PtrRefViewer> viewers;  // 查看此对象的其他指针/引用
    CodeRange objectNameRange;
};

// 多态分发点
struct PolymorphicSite {
    QString description;
    QString baseType;
    QString derivedType;
    QString mechanism;
    int startPos = 0;
    int endPos = 0;
};

// 逐步调试的一个执行步骤
struct ExecutionStep {
    int stepIndex = 0;
    QString description;
    int lineNumber = -1;    // 源代码中行号
    QString codeSnippet;    // 代码行文本
    QStringList activeObjectNames;  // 该步骤中活跃的对象
    QVector<PolymorphicSite> polySites; // 到该步骤为止可见的多态点
    QStringList newlyCreatedObjects;    // 该步骤中创建的对象
    int stmtEndPos = 0; // 该步骤语句的结束位置
};

// 完整执行轨迹
struct ExecutionTrace {
    QVector<ExecutionStep> steps;
    int totalSteps() const { return steps.size(); }
    bool isValid() const { return !steps.isEmpty(); }
};

// 编辑器注解的高亮类别
enum class HighlightKind { ClassName, ObjectName, VirtualFunc, Inheritance };

struct HighlightToken {
    CodeRange range;
    HighlightKind kind;
    QString text;
};

struct ParseResult {
    QVector<ClassInfo> classes;
    QVector<ObjectInstance> objects;
    QStringList errors;
    bool polymorphicDetected = false;
    QString basePtrName;
    QString basePtrType;
    QString derivedObjName;
    QVector<PolymorphicSite> polySites;
    QVector<HighlightToken> highlightTokens;
    ExecutionTrace executionTrace;
};
