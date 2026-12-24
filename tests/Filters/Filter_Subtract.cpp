/***********************************************************************************************************************
*                                                                                                                      *
* ngscopeclient                                                                                                        *
*                                                                                                                      *
* Copyright (c) 2012-2026 Andrew D. Zonenberg and contributors                                                         *
* All rights reserved.                                                                                                 *
*                                                                                                                      *
* Redistribution and use in source and binary forms, with or without modification, are permitted provided that the     *
* following conditions are met:                                                                                        *
*                                                                                                                      *
*    * Redistributions of source code must retain the above copyright notice, this list of conditions, and the         *
*      following disclaimer.                                                                                           *
*                                                                                                                      *
*    * Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the       *
*      following disclaimer in the documentation and/or other materials provided with the distribution.                *
*                                                                                                                      *
*    * Neither the name of the author nor the names of any contributors may be used to endorse or promote products     *
*      derived from this software without specific prior written permission.                                           *
*                                                                                                                      *
* THIS SOFTWARE IS PROVIDED BY THE AUTHORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED   *
* TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL *
* THE AUTHORS BE HELD LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES        *
* (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR       *
* BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT *
* (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE       *
* POSSIBILITY OF SUCH DAMAGE.                                                                                          *
*                                                                                                                      *
***********************************************************************************************************************/

/**
	@file
	@author Andrew D. Zonenberg
	@brief Unit test for Subtract filter
 */
#ifdef _CATCH2_V3
#include <catch2/catch_all.hpp>
#else
#include <catch2/catch.hpp>
#endif

#include "../../lib/scopehal/scopehal.h"
#include "../../lib/scopehal/TestWaveformSource.h"
#include "../../lib/scopeprotocols/scopeprotocols.h"
#include "Filters.h"

using namespace std;

void SubtractCpu(UniformAnalogWaveform* pout, UniformAnalogWaveform* pa, UniformAnalogWaveform* pb);
void SubtractCpu(UniformAnalogWaveform* pout, UniformAnalogWaveform* pa, float scalar);
void SubtractCpu(UniformAnalogWaveform* pout, float scalar, UniformAnalogWaveform* pa);

TEST_CASE("Filter_Subtract_Vec_Vec")
{
	auto filter = dynamic_cast<SubtractFilter*>(Filter::CreateFilter("Subtract", "#ffffff"));
	REQUIRE(filter != nullptr);
	filter->AddRef();

	//Set up executor for the graph
	FilterGraphExecutor exec;
	set<FlowGraphNode*> nodes;
	nodes.emplace(filter);

	//Create two empty input waveforms
	const size_t depth = 100000;
	UniformAnalogWaveform ua;
	UniformAnalogWaveform ub;
	UniformAnalogWaveform ubase;
	UniformAnalogWaveform golden;
	golden.Resize(depth);

	//Set up filter configuration
	g_scope->GetOscilloscopeChannel(0)->SetData(&ua, 0);
	g_scope->GetOscilloscopeChannel(1)->SetData(&ub, 0);
	filter->SetInput("IN+", g_scope->GetOscilloscopeChannel(0));
	filter->SetInput("IN-", g_scope->GetOscilloscopeChannel(1));

	const size_t niter = 5;
	for(size_t i=0; i<niter; i++)
	{
		SECTION(string("Iteration ") + to_string(i))
		{
			LogVerbose("Iteration %zu\n", i);
			LogIndenter li;

			//Create two random input waveforms
			FillRandomWaveform(&ua, g_rng, depth);
			FillRandomWaveform(&ub, g_rng, depth);

			//Set up the filter (don't count this towards execution time)
			ua.PrepareForGpuAccess();
			ub.PrepareForGpuAccess();

			//Run the filter once without looking at results, to make sure caches are hot and buffers are allocated etc
			exec.RunBlocking(nodes);

			//Baseline on the CPU
			double start = GetTime();
			SubtractCpu(&golden, &ua, &ub);
			double tbase = GetTime() - start;
			LogVerbose("CPU: %.2f ms\n", tbase * 1000);

			start = GetTime();
			exec.RunBlocking(nodes);
			double dt = GetTime() - start;
			LogVerbose("GPU: %.2f ms, %.2fx speedup\n", dt * 1000, tbase / dt);

			VerifyMatchingResult(golden.m_samples, dynamic_cast<UniformAnalogWaveform*>(filter->GetData(0))->m_samples, 1e-6);
		}
	}

	g_scope->GetOscilloscopeChannel(0)->Detach(0);
	g_scope->GetOscilloscopeChannel(1)->Detach(0);

	filter->Release();
}
TEST_CASE("Filter_Subtract_Sca_Vec")
{
	auto filter = dynamic_cast<SubtractFilter*>(Filter::CreateFilter("Subtract", "#ffffff"));
	REQUIRE(filter != nullptr);
	filter->AddRef();
	auto constant = dynamic_cast<ConstantFilter*>(Filter::CreateFilter("Constant", "#ffffff"));
	REQUIRE(constant != nullptr);
	constant->AddRef();

	//Set up executor for the graph
	FilterGraphExecutor exec;
	set<FlowGraphNode*> nodes;
	nodes.emplace(filter);
	nodes.emplace(constant);

	//Create two empty input waveforms
	const size_t depth = 100000;
	UniformAnalogWaveform ua;
	UniformAnalogWaveform ubase;
	UniformAnalogWaveform golden;
	ubase.Resize(depth);
	golden.Resize(depth);

	//Set up filter configuration
	g_scope->GetOscilloscopeChannel(0)->SetData(&ua, 0);
	filter->SetInput("IN+", constant);
	filter->SetInput("IN-", g_scope->GetOscilloscopeChannel(0));

	uniform_real_distribution<float> dist(-100.0f, 100.0f);
	const size_t niter = 5;
	for(size_t i=0; i<niter; i++)
	{
		SECTION(string("Iteration ") + to_string(i))
		{
			LogVerbose("Iteration %zu\n", i);
			LogIndenter li;

			//Create two random input waveforms
			FillRandomWaveform(&ua, g_rng, depth);
			constant->GetParameter("Value").SetFloatVal(dist(g_rng));

			//Set up the filter (don't count this towards execution time)
			ua.PrepareForGpuAccess();

			//Run the filter once without looking at results, to make sure caches are hot and buffers are allocated etc
			exec.RunBlocking(nodes);

			//Baseline on the CPU
			double start = GetTime();
			SubtractCpu(&golden, constant->GetScalarValue(0), &ua);
			double tbase = GetTime() - start;
			LogVerbose("CPU: %.2f ms\n", tbase * 1000);

			start = GetTime();
			exec.RunBlocking(nodes);
			double dt = GetTime() - start;
			LogVerbose("GPU: %.2f ms, %.2fx speedup\n", dt * 1000, tbase / dt);

			VerifyMatchingResult(golden.m_samples, dynamic_cast<UniformAnalogWaveform*>(filter->GetData(0))->m_samples, 1e-6);
		}
	}

	g_scope->GetOscilloscopeChannel(0)->Detach(0);

	filter->Release();
	constant->Release();
}
TEST_CASE("Filter_Subtract_Vec_Sca")
{
	auto filter = dynamic_cast<SubtractFilter*>(Filter::CreateFilter("Subtract", "#ffffff"));
	REQUIRE(filter != nullptr);
	filter->AddRef();
	auto constant = dynamic_cast<ConstantFilter*>(Filter::CreateFilter("Constant", "#ffffff"));
	REQUIRE(constant != nullptr);
	constant->AddRef();

	//Set up executor for the graph
	FilterGraphExecutor exec;
	set<FlowGraphNode*> nodes;
	nodes.emplace(filter);
	nodes.emplace(constant);

	//Create two empty input waveforms
	const size_t depth = 100000;
	UniformAnalogWaveform ua;
	UniformAnalogWaveform ubase;
	UniformAnalogWaveform golden;
	ubase.Resize(depth);
	golden.Resize(depth);

	//Set up filter configuration
	g_scope->GetOscilloscopeChannel(0)->SetData(&ua, 0);
	filter->SetInput("IN+", g_scope->GetOscilloscopeChannel(0));
	filter->SetInput("IN-", constant);

	uniform_real_distribution<float> dist(-100.0f, 100.0f);
	const size_t niter = 5;
	for(size_t i=0; i<niter; i++)
	{
		SECTION(string("Iteration ") + to_string(i))
		{
			LogVerbose("Iteration %zu\n", i);
			LogIndenter li;

			//Create two random input waveforms
			FillRandomWaveform(&ua, g_rng, depth);
			constant->GetParameter("Value").SetFloatVal(dist(g_rng));

			//Set up the filter (don't count this towards execution time)
			ua.PrepareForGpuAccess();

			//Run the filter once without looking at results, to make sure caches are hot and buffers are allocated etc
			exec.RunBlocking(nodes);

			//Baseline on the CPU
			double start = GetTime();
			SubtractCpu(&golden, &ua, constant->GetScalarValue(0));
			double tbase = GetTime() - start;
			LogVerbose("CPU: %.2f ms\n", tbase * 1000);

			start = GetTime();
			exec.RunBlocking(nodes);
			double dt = GetTime() - start;
			LogVerbose("GPU: %.2f ms, %.2fx speedup\n", dt * 1000, tbase / dt);

			VerifyMatchingResult(golden.m_samples, dynamic_cast<UniformAnalogWaveform*>(filter->GetData(0))->m_samples, 1e-6);
		}
	}

	g_scope->GetOscilloscopeChannel(0)->Detach(0);

	filter->Release();
	constant->Release();
}

void SubtractCpu(UniformAnalogWaveform* pout, UniformAnalogWaveform* pa, UniformAnalogWaveform* pb)
{
	REQUIRE(pout != nullptr);
	REQUIRE(pa != nullptr);
	REQUIRE(pb != nullptr);
	REQUIRE(pout->size() == pa->size());
	REQUIRE(pa->size() == pb->size());

	pout->PrepareForCpuAccess();
	pa->PrepareForCpuAccess();
	pb->PrepareForCpuAccess();

	float* out = pout->m_samples.GetCpuPointer();

	size_t len = pa->size();

	for(size_t i=0; i<len; i++)
		out[i] = pa->m_samples[i] - pb->m_samples[i];

	pout->MarkModifiedFromCpu();
}

void SubtractCpu(UniformAnalogWaveform* pout, UniformAnalogWaveform* pa, float scalar)
{
	REQUIRE(pout != nullptr);
	REQUIRE(pa != nullptr);
	REQUIRE(pout->size() == pa->size());

	pout->PrepareForCpuAccess();
	pa->PrepareForCpuAccess();

	float* out = pout->m_samples.GetCpuPointer();

	size_t len = pa->size();

	for(size_t i=0; i<len; i++)
		out[i] = pa->m_samples[i] - scalar;

	pout->MarkModifiedFromCpu();
}
void SubtractCpu(UniformAnalogWaveform* pout, float scalar, UniformAnalogWaveform* pa)
{
	REQUIRE(pout != nullptr);
	REQUIRE(pa != nullptr);
	REQUIRE(pout->size() == pa->size());

	pout->PrepareForCpuAccess();
	pa->PrepareForCpuAccess();

	float* out = pout->m_samples.GetCpuPointer();

	size_t len = pa->size();

	for(size_t i=0; i<len; i++)
		out[i] = scalar - pa->m_samples[i];

	pout->MarkModifiedFromCpu();
}
