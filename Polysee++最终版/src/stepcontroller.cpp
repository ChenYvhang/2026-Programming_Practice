#include "stepcontroller.h"

StepController::StepController(QObject *parent)
    : QObject(parent)
    , m_currentStep(-1)
{
}

void StepController::loadTrace(const ExecutionTrace &trace)
{
    m_trace = trace;
    m_currentStep = m_trace.isValid() ? 0 : -1;
    emit traceLoaded(totalSteps());
    if (m_currentStep >= 0 && m_currentStep < totalSteps()) {
        emit stepChanged(m_currentStep, m_trace.steps[m_currentStep]);
    }
}

void StepController::clear()
{
    m_trace = ExecutionTrace();
    m_currentStep = -1;
    emit traceCleared();
}

int StepController::totalSteps() const
{
    return m_trace.totalSteps();
}

bool StepController::hasTrace() const
{
    return m_trace.isValid();
}

bool StepController::canStepForward() const
{
    return m_currentStep >= 0 && m_currentStep < totalSteps() - 1;
}

bool StepController::canStepBackward() const
{
    return m_currentStep > 0;
}

bool StepController::isAtStart() const
{
    return m_currentStep <= 0;
}

bool StepController::isAtEnd() const
{
    return m_currentStep >= totalSteps() - 1;
}

const ExecutionStep* StepController::currentStepData() const
{
    if (m_currentStep >= 0 && m_currentStep < totalSteps()) {
        return &m_trace.steps[m_currentStep];
    }
    return nullptr;
}

QString StepController::currentDescription() const
{
    if (const ExecutionStep *step = currentStepData()) {
        return step->description;
    }
    return QString();
}

int StepController::currentLineNumber() const
{
    if (const ExecutionStep *step = currentStepData()) {
        return step->lineNumber;
    }
    return -1;
}

void StepController::stepForward()
{
    if (!canStepForward()) {
        return;
    }
    m_currentStep++;
    emit stepChanged(m_currentStep, m_trace.steps[m_currentStep]);
}

void StepController::stepBackward()
{
    if (!canStepBackward()) {
        return;
    }
    m_currentStep--;
    emit stepChanged(m_currentStep, m_trace.steps[m_currentStep]);
}

void StepController::stepTo(int stepIndex)
{
    if (stepIndex < 0 || stepIndex >= totalSteps()) {
        return;
    }
    if (stepIndex == m_currentStep) {
        return;
    }
    m_currentStep = stepIndex;
    emit stepChanged(m_currentStep, m_trace.steps[m_currentStep]);
}

void StepController::stepToStart()
{
    stepTo(0);
}

void StepController::stepToEnd()
{
    stepTo(totalSteps() - 1);
}
