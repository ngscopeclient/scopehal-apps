#pragma once

#ifdef _CATCH2_V3
#include <catch2/catch_all.hpp>
#else
#include <catch2/catch.hpp>
#endif

#include "../../lib/scopehal/scopehal.h"
#include "../../lib/scopehal/TestWaveformSource.h"
#include "../../lib/scopeprotocols/scopeprotocols.h"
#include "Filters.h"

enum InputType
{
	Scalar,
	UniformVec,
	SparseVec
};

using namespace std;

class ArithmeticFilterFixture
{
public:
	~ArithmeticFilterFixture();
	void Setup(const std::string& filterName,
		InputType typeA,
		InputType typeB,
		Unit unitA = Unit::UNIT_VOLTS,
		Unit unitB = Unit::UNIT_VOLTS);
	template<typename Operation>
	void Run(Operation op)
	{
		// Don't test for uniform/sparse mixed
		if((this->inputs[0] == UniformVec && this->inputs[1] == SparseVec) ||
			(this->inputs[0] == SparseVec && this->inputs[1] == UniformVec))
		{
			return;
		}

		uniform_real_distribution<float> dist(-100.0f, 100.0f);
		string name = this->GetName();
		for(size_t i = 0; i < niter; i++)
		{
			SECTION(name + string(" Iteration ") + to_string(i))
			{
				LogVerbose("%s Iteration %zu\n", name.c_str(), i);
				LogIndenter li;

				// Randomize input data
				for(size_t j = 0; j < 2; j++)
				{
					if(this->inputs[j] == UniformVec)
						FillRandomWaveform(&this->uniform[j], g_rng, depth);
					if(this->inputs[j] == SparseVec)
						FillRandomWaveform(&this->sparse[j], g_rng, depth);
					if(this->inputs[j] == Scalar)
						this->constants[j]->GetParameter("Value").SetFloatVal(dist(g_rng));
				}

				// Prepare caches, buffers etc.
				this->exec.RunBlocking(this->nodes);

				// Calculate reference and CPU baseline
				double start = GetTime();
				this->PrepareCpuAccess();
				for(size_t j = 0; j < this->len(); j++)
					this->golden[j] = op(this->GetSample(0, j), this->GetSample(1, j));
				double tbase = GetTime() - start;
				this->golden.MarkModifiedFromCpu();
				LogVerbose("CPU: %.2f ms\n", tbase * 1000);

				// Execute filter, this time on the clock
				start = GetTime();
				this->exec.RunBlocking(this->nodes);
				double tfilter = GetTime() - start;

				LogVerbose("GPU: %.2f ms, %.2fx speedup\n", tfilter * 1000, tbase / tfilter);

				// Verify results
				if(this->ScalarOutput())
				{
					float error = fabs(this->filter->GetScalarValue(0) - this->golden[0]);
					REQUIRE(error < tolerance * max(1.0f, fabs(this->golden[0])));
				}
				else if(this->inputs[0] == SparseVec || inputs[1] == SparseVec)
				{
					auto result = dynamic_cast<SparseAnalogWaveform*>(this->filter->GetData(0));
					REQUIRE(result != nullptr);
					VerifyMatchingResult(this->golden, result->m_samples, tolerance);
				}
				else
				{
					auto result = dynamic_cast<UniformAnalogWaveform*>(this->filter->GetData(0));
					REQUIRE(result != nullptr);
					VerifyMatchingResult(this->golden, result->m_samples, tolerance);
				}
			}
		}
	}

private:
	void ConfigInput(size_t idx, InputType type, Unit unit);
	void PrepareGpuAccess();
	void PrepareCpuAccess();
	string GetName();
	string InputName(size_t i);
	inline bool ScalarOutput() const { return this->inputs[0] == Scalar && this->inputs[1] == Scalar; }
	inline size_t len() const { return this->ScalarOutput() ? 1 : depth; }

	float GetSample(size_t input, size_t idx);

	static constexpr size_t depth = 100000;
	static constexpr size_t niter = 5;
	static constexpr float tolerance = 1e-6;
	// Filter to test
	Filter* filter = nullptr;
	FilterGraphExecutor exec;
	std::set<FlowGraphNode*> nodes;
	std::array<InputType, 2> inputs;
	std::array<UniformAnalogWaveform, 2> uniform;
	std::array<SparseAnalogWaveform, 2> sparse;
	std::array<ConstantFilter*, 2> constants{};
	AcceleratorBuffer<float> golden;
	string filterName;
};
