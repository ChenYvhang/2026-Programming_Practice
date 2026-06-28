#pragma once
#include <QObject>
#include "model/parseddata.h"

class StepController : public QObject {
    Q_OBJECT
public:
    explicit StepController(QObject *parent = nullptr);

    void loadTrace(const ExecutionTrace &trace);
    void clear();

    // 步骤导航
    int currentStep() const { return m_currentStep; }
    int totalSteps() const;
    bool hasTrace() const;
    bool canStepForward() const;
    bool canStepBackward() const;
    bool isAtStart() const;
    bool isAtEnd() const;

    const ExecutionStep* currentStepData() const;
    QString currentDescription() const;
    int currentLineNumber() const;

public slots:
    void stepForward();
    void stepBackward();
    void stepTo(int stepIndex);
    void stepToStart();
    void stepToEnd();

signals:
    void stepChanged(int stepIndex, const ExecutionStep &step);
    void traceLoaded(int totalSteps);
    void traceCleared();

private:
    ExecutionTrace m_trace;
    int m_currentStep = -1;
};
