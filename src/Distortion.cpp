#include "plugin.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

// Distortion (Warrior Audio Labs): polyphonic waveshaping distortion.
// Curves: Swift tanh (default), hard clip, foldback; plus asymmetry,
// one-pole tone lowpass, bit-depth crush and mix. Normalised domain
// x = volts/5 in, x5 out, clamped to +/-10 V (Tri Voice Drums convention).
// Param/input/output enum order = panel creation (tab) order.

static float dSan(float v) { return std::isfinite(v) ? v : 0.f; }
static int dClampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float dClampf(float v, float lo, float hi) { v = dSan(v); return v < lo ? lo : (v > hi ? hi : v); }
static float dClamp01(float v) { return dClampf(v, 0.f, 1.f); }
static float parseFirstFloat(const std::string& s, bool* ok) {
	const char* c = s.c_str();
	while (*c && !((*c >= '0' && *c <= '9') || *c == '-' || *c == '+')) c++;
	if (!*c) { if (ok) *ok = false; return 0.f; }
	char* end = nullptr;
	float v = std::strtof(c, &end);
	if (ok) *ok = end != c && std::isfinite(v);
	return v;
}
static float dFold(float z) {
	const float pi = 3.14159265358979f;
	float sn = dClampf(std::sin(z * pi * 0.5f), -1.f, 1.f);
	return (2.f / pi) * std::asin(sn);
}

struct Distortion : Module {
	enum ParamId {
		DRIVE_PARAM, ASYMMETRY_PARAM, TONE_PARAM, BITS_PARAM, MIX_PARAM, OUTPUT_LEVEL_PARAM,
		BYPASS_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		AUDIO_IN, DRIVE_CV, MIX_CV, ASYMMETRY_CV, TONE_CV, BITS_CV,
		INPUTS_LEN
	};
	enum OutputId { AUDIO_OUT, OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	int curveMode = 0; // 0 Swift tanh, 1 Hard clip, 2 Foldback
	float toneState[16] = {};

	struct DriveQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			auto* m = dynamic_cast<Distortion*>(module);
			float d = m ? m->effDriveMono() : dClamp01(getValue());
			float gain = 1.f + d * 20.f;
			return string::f("%.1f%% (gain x%.1f)", d * 100.f, gain);
		}
		void setDisplayValueString(std::string s) override {
			bool ok = false;
			float v = parseFirstFloat(s, &ok);
			if (ok) setValue(dClampf(v / 100.f, getMinValue(), getMaxValue()));
		}
	};
	struct AsymmetryQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			auto* m = dynamic_cast<Distortion*>(module);
			float a = m ? m->effAsymmetryMono() : dClampf(getValue(), -1.f, 1.f);
			return string::f("%+.1f%%", a * 100.f);
		}
		void setDisplayValueString(std::string s) override {
			bool ok = false;
			float v = parseFirstFloat(s, &ok);
			if (ok) setValue(dClampf(v / 100.f, getMinValue(), getMaxValue()));
		}
	};
	struct ToneQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			auto* m = dynamic_cast<Distortion*>(module);
			float t = m ? m->effToneMono() : dClamp01(getValue());
			return string::f("%.1f%%", t * 100.f);
		}
		void setDisplayValueString(std::string s) override {
			bool ok = false;
			float v = parseFirstFloat(s, &ok);
			if (ok) setValue(dClampf(v / 100.f, getMinValue(), getMaxValue()));
		}
	};
	struct BitsQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			auto* m = dynamic_cast<Distortion*>(module);
			int b = m ? m->effBitsMono() : dClampi((int) std::round(getValue()), 2, 16);
			if (b >= 16) return string::f("16 bits (off)");
			return string::f("%d bits", b);
		}
		void setDisplayValueString(std::string s) override {
			bool ok = false;
			float v = parseFirstFloat(s, &ok);
			if (ok) setValue(dClampf(std::round(v), getMinValue(), getMaxValue()));
		}
	};
	struct MixQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			auto* m = dynamic_cast<Distortion*>(module);
			float mm = m ? m->effMixMono() : dClamp01(getValue());
			return string::f("%.1f%%", mm * 100.f);
		}
		void setDisplayValueString(std::string s) override {
			bool ok = false;
			float v = parseFirstFloat(s, &ok);
			if (ok) setValue(dClampf(v / 100.f, getMinValue(), getMaxValue()));
		}
	};
	struct OutputQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			auto* m = dynamic_cast<Distortion*>(module);
			float o = m ? m->effOutputMono() : dClamp01(getValue());
			if (!(o > 0.f)) return string::f("0%% (-inf dB)");
			float db = 20.f * std::log10(o);
			return string::f("%.1f%% (%.1f dB)", o * 100.f, db);
		}
		void setDisplayValueString(std::string s) override {
			bool ok = false;
			float v = parseFirstFloat(s, &ok);
			if (ok) setValue(dClampf(v / 100.f, getMinValue(), getMaxValue()));
		}
	};

	Distortion() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configParam<DriveQuantity>(DRIVE_PARAM, 0.f, 1.f, 0.25f, "Drive");
		configParam<AsymmetryQuantity>(ASYMMETRY_PARAM, -1.f, 1.f, 0.f, "Asymmetry");
		configParam<ToneQuantity>(TONE_PARAM, 0.f, 1.f, 1.f, "Tone");
		configParam<BitsQuantity>(BITS_PARAM, 2.f, 16.f, 16.f, "Bits");
		getParamQuantity(BITS_PARAM)->snapEnabled = true;
		configParam<MixQuantity>(MIX_PARAM, 0.f, 1.f, 1.f, "Mix");
		configParam<OutputQuantity>(OUTPUT_LEVEL_PARAM, 0.f, 1.f, 1.f, "Output Level");
		configSwitch(BYPASS_PARAM, 0.f, 1.f, 0.f, "Bypass", {"Off", "On"});

		configInput(AUDIO_IN, "Audio Input");
		configInput(DRIVE_CV, "Drive CV Input");
		configInput(MIX_CV, "Mix CV Input");
		configInput(ASYMMETRY_CV, "Asymmetry CV Input");
		configInput(TONE_CV, "Tone CV Input");
		configInput(BITS_CV, "Bits CV Input");
		configOutput(AUDIO_OUT, "Audio Output");
	}

	float paramVal(int pid) { return dSan(params[pid].getValue()); }
	bool connected(int iid) { return inputs[iid].isConnected(); }
	int polyCh(int iid) { return connected(iid) ? std::max(0, inputs[iid].getChannels()) : 0; }
	// Swift CV rule: per-channel CV, channel-0 fallback when the CV
	// cable has fewer channels than the audio channel being processed.
	float cvVolts(int iid, int ch) {
		if (!connected(iid)) return 0.f;
		int n = inputs[iid].getChannels();
		if (n <= 0) return 0.f;
		int idx = ch < n ? ch : 0;
		return dSan(inputs[iid].getVoltage(idx));
	}
	float cvVoltsMono(int iid) { return cvVolts(iid, 0); }

	float effDriveMono() { return dClamp01(paramVal(DRIVE_PARAM) + cvVoltsMono(DRIVE_CV) / 10.f); }
	float effAsymmetryMono() { return dClampf(paramVal(ASYMMETRY_PARAM) + cvVoltsMono(ASYMMETRY_CV) / 5.f, -1.f, 1.f); }
	float effToneMono() { return dClamp01(paramVal(TONE_PARAM) + cvVoltsMono(TONE_CV) / 10.f); }
	int effBitsMono() { return dClampi((int) std::round(paramVal(BITS_PARAM) + cvVoltsMono(BITS_CV)), 2, 16); }
	float effMixMono() { return dClamp01(paramVal(MIX_PARAM) + cvVoltsMono(MIX_CV) / 10.f); }
	float effOutputMono() { return dClamp01(paramVal(OUTPUT_LEVEL_PARAM)); }

	void process(const ProcessArgs& args) override {
		(void) args;
		int n = dClampi(polyCh(AUDIO_IN), 0, 16);
		outputs[AUDIO_OUT].setChannels(n);
		if (n <= 0) return;

		bool bypass = paramVal(BYPASS_PARAM) > 0.5f;
		if (bypass) {
			for (int ch = 0; ch < n; ch++) {
				float in = dSan(inputs[AUDIO_IN].getVoltage(ch));
				toneState[ch] = in / 5.f;
				outputs[AUDIO_OUT].setVoltage(ch, dClampf(in, -10.f, 10.f));
			}
			return;
		}

		float driveKnob = paramVal(DRIVE_PARAM);
		float asymKnob = paramVal(ASYMMETRY_PARAM);
		float toneKnob = paramVal(TONE_PARAM);
		float bitsKnob = paramVal(BITS_PARAM);
		float mixKnob = paramVal(MIX_PARAM);
		float outLevel = paramVal(OUTPUT_LEVEL_PARAM);

		for (int ch = 0; ch < n; ch++) {
			float x = dSan(inputs[AUDIO_IN].getVoltage(ch)) / 5.f;

			// 1. Drive
			float d = dClamp01(driveKnob + cvVolts(DRIVE_CV, ch) / 10.f);
			float g = 1.f + d * 20.f;
			float s = 1.f / (1.f + d * 0.5f);

			// 2. Asymmetry
			float a = dClampf(asymKnob + cvVolts(ASYMMETRY_CV, ch) / 5.f, -1.f, 1.f);
			float o = a * 0.5f;

			// 3. Curve (offset subtracted so silence stays silent)
			float y;
			if (curveMode == 1) {
				y = (dClampf((x + o) * g, -1.f, 1.f) - dClampf(o * g, -1.f, 1.f)) * s;
			} else if (curveMode == 2) {
				float k = g * s;
				y = dFold((x + o) * k) - dFold(o * k);
			} else {
				y = (std::tanh((x + o) * g) - std::tanh(o * g)) * s;
			}
			y = dClampf(y, -1.f, 1.f);

			// 4. Tone: one-pole lowpass, bypass (coeff 1) at t >= 0.999
			float t = dClamp01(toneKnob + cvVolts(TONE_CV, ch) / 10.f);
			float c = (t >= 0.999f) ? 1.f : 0.03f + 0.97f * t * t;
			toneState[ch] = dSan(toneState[ch] + c * (y - toneState[ch]));
			y = toneState[ch];

			// 5. Bits: quantise below 16 (1 V = 1 bit)
			int b = dClampi((int) std::round(bitsKnob + cvVolts(BITS_CV, ch)), 2, 16);
			if (b < 16) {
				float steps = std::pow(2.f, (float) (b - 1));
				y = std::round(y * steps) / steps;
			}

			// 6. Mix with dry normalised input
			float mm = dClamp01(mixKnob + cvVolts(MIX_CV, ch) / 10.f);
			float mixed = x * (1.f - mm) + y * mm;

			// 7. Output level, back to volts, clamp +/-10 V
			float volts = dClampf(mixed * outLevel * 5.f, -10.f, 10.f);
			outputs[AUDIO_OUT].setVoltage(ch, volts);
		}
	}

	void onReset() override {
		Module::onReset();
		for (int i = 0; i < 16; i++) toneState[i] = 0.f;
		curveMode = 0;
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "curve", json_integer(curveMode));
		return rootJ;
	}
	void dataFromJson(json_t* rootJ) override {
		if (!rootJ) return;
		json_t* cm = json_object_get(rootJ, "curve");
		if (cm && json_is_integer(cm)) curveMode = dClampi((int) json_integer_value(cm), 0, 2);
	}
};

struct DistortionWidget : ModuleWidget {
	DistortionWidget(Distortion* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Distortion.svg")));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// Params, top-to-bottom, left-to-right
		addParam(createParamCentered<RoundBlackKnob>(Vec(44.f, 44.f), module, Distortion::DRIVE_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(133.f, 44.f), module, Distortion::ASYMMETRY_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(44.f, 92.f), module, Distortion::TONE_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(133.f, 92.f), module, Distortion::BITS_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(44.f, 140.f), module, Distortion::MIX_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(133.f, 140.f), module, Distortion::OUTPUT_LEVEL_PARAM));
		addParam(createParamCentered<CKSS>(Vec(44.f, 292.f), module, Distortion::BYPASS_PARAM));

		// Inputs
		addInput(createInputCentered<PJ301MPort>(Vec(44.f, 196.f), module, Distortion::AUDIO_IN));
		addInput(createInputCentered<PJ301MPort>(Vec(89.f, 196.f), module, Distortion::DRIVE_CV));
		addInput(createInputCentered<PJ301MPort>(Vec(133.f, 196.f), module, Distortion::MIX_CV));
		addInput(createInputCentered<PJ301MPort>(Vec(44.f, 244.f), module, Distortion::ASYMMETRY_CV));
		addInput(createInputCentered<PJ301MPort>(Vec(89.f, 244.f), module, Distortion::TONE_CV));
		addInput(createInputCentered<PJ301MPort>(Vec(133.f, 244.f), module, Distortion::BITS_CV));

		// Output
		addOutput(createOutputCentered<PJ301MPort>(Vec(133.f, 292.f), module, Distortion::AUDIO_OUT));
	}

	void appendContextMenu(Menu* menu) override {
		auto* m = dynamic_cast<Distortion*>(module);
		if (!m) return;
		menu->addChild(new MenuSeparator);
		const char* cur = m->curveMode == 1 ? "Hard clip" : (m->curveMode == 2 ? "Foldback" : "Swift tanh");
		menu->addChild(createSubmenuItem("Drive curve", cur, [=](Menu* sub) {
			sub->addChild(createMenuItem("Swift tanh", m->curveMode == 0 ? "On" : "", [=]() { m->curveMode = 0; }));
			sub->addChild(createMenuItem("Hard clip", m->curveMode == 1 ? "On" : "", [=]() { m->curveMode = 1; }));
			sub->addChild(createMenuItem("Foldback", m->curveMode == 2 ? "On" : "", [=]() { m->curveMode = 2; }));
		}));
	}
};

Model* modelDistortion = createModel<Distortion, DistortionWidget>("Distortion");
