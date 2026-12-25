#include "ArithmeticFilterFixture.h"

void ArithmeticFilterFixture::Setup(const std::string& name, InputType typeA, InputType typeB, Unit unitA, Unit unitB)
{
	this->filterName = name;
	this->filter = Filter::CreateFilter(filterName, "#ffffff");
	REQUIRE(this->filter != nullptr);
	this->filter->AddRef();
	this->nodes.emplace(this->filter);

	this->ConfigInput(0, typeA, unitA);
	this->ConfigInput(1, typeB, unitB);

	this->golden.resize(this->len());
}

void ArithmeticFilterFixture::ConfigInput(size_t idx, InputType type, Unit unit)
{
	this->inputs[idx] = type;
	if(type == InputType::Scalar)
	{
		ConstantFilter* constant = dynamic_cast<ConstantFilter*>(Filter::CreateFilter("Constant", "#ffffff"));
		REQUIRE(constant != nullptr);
		constant->GetParameter("Unit").SetIntVal(unit.GetType());
		constant->AddRef();
		this->nodes.emplace(constant);
		this->constants[idx] = constant;
		// Set constant as input
		this->filter->SetInput(idx, constant);
	}
	else
	{
		auto ch = g_scope->GetOscilloscopeChannel(idx);
		ch->SetYAxisUnits(unit, 0);
		if(type == InputType::UniformVec)
		{
			ch->SetData(&this->uniform[idx], 0);
		}
		else
		{
			ch->SetData(&this->sparse[idx], 0);
		}
		this->filter->SetInput(idx, ch);
	}
}

ArithmeticFilterFixture::~ArithmeticFilterFixture()
{
	// Delete Filter
	if(this->filter)
		this->filter->Release();

	for(size_t i = 0; i < 2; i++)
	{
		// Detach scope channels
		auto channel = g_scope->GetOscilloscopeChannel(i);
		if(channel)
		{
			// Reset channel
			channel->SetYAxisUnits(Unit::UNIT_VOLTS, 0);
			// Remove waveform
			channel->Detach(0);
		}

		// Delete constants
		if(constants[i])
			constants[i]->Release();
	}
}

void ArithmeticFilterFixture::PrepareGpuAccess()
{
	for(size_t j = 0; j < 2; j++)
	{
		if(this->inputs[j] == InputType::UniformVec)
			this->uniform[j].PrepareForGpuAccess();
		if(this->inputs[j] == InputType::SparseVec)
			this->sparse[j].PrepareForGpuAccess();
	}
}
void ArithmeticFilterFixture::PrepareCpuAccess()
{
	golden.PrepareForCpuAccess();
	for(size_t j = 0; j < 2; j++)
	{
		if(this->inputs[j] == InputType::UniformVec)
			this->uniform[j].PrepareForCpuAccess();
		if(this->inputs[j] == InputType::SparseVec)
			this->sparse[j].PrepareForCpuAccess();
	}
}
float ArithmeticFilterFixture::GetSample(size_t input, size_t idx)
{
	switch(this->inputs[input])
	{
		case Scalar:
			return this->constants[input]->GetScalarValue(0);
		case UniformVec:
			return this->uniform[input].m_samples[idx];
		case SparseVec:
			return this->sparse[input].m_samples[idx];
	}
	return 0;
}

string ArithmeticFilterFixture::GetName()
{
	return this->filterName + " " + this->InputName(0) + " with " + this->InputName(1);
}
string ArithmeticFilterFixture::InputName(size_t i)
{
	switch(this->inputs[i])
	{
		case(Scalar):
			return "Scalar";
		case(UniformVec):
			return "Uniform Vector";
		case(SparseVec):
			return "Sparse Vector";
	}
	return "Unknown";
}
