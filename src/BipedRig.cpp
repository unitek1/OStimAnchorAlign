#include "BipedRig.h"

namespace OAA
{
	std::shared_ptr<const BipedRig> BipedRig::Resolve(RE::NiAVObject* root)
	{
		// ABC sometimes uses the opposite bracket suffix on the actual joint and
		// the standard name on a helper. Keep the anatomical side before the suffix.
		auto pick = [&](std::initializer_list<const char*> names) {
			for (auto name : names) {
				if (auto node = root->GetObjectByName(name))
					return node->name;
			}
			return RE::BSFixedString{};
		};
		auto rig = std::make_shared<BipedRig>();
		rig->pelvis = pick({ "NPC Pelvis [Pelv]", "NPC Pelvis" });
		rig->chest = pick({ "NPC Spine2 [Spn2]", "NPC Spine2" });
		if (rig->pelvis.empty() || rig->chest.empty() || root->GetObjectByName("Boar_Head"))
			return {};

		rig->legs[0] = {
			pick({ "NPC L Thigh [RThg]", "NPC L Thigh [LThg]", "NPC L Thigh" }),
			pick({ "NPC L Calf [RClf]", "NPC L Calf [LClf]", "NPC L Calf" }),
			pick({ "NPC L Foot [Rft ]", "NPC L Foot [Lft ]", "NPC L Foot [LLft ]", "NPC L Foot" }),
			pick({ "NPC L Toe0 [RToe]", "NPC L Toe0 [LToe]", "NPC L Toe0" })
		};
		rig->legs[1] = {
			pick({ "NPC R Thigh [LThg]", "NPC R Thigh [RThg]", "NPC R Thigh" }),
			pick({ "NPC R Calf [LClf]", "NPC R Calf [RClf]", "NPC R Calf" }),
			pick({ "NPC R Foot [Lft ]", "NPC R Foot [Rft ]", "NPC R Foot" }),
			pick({ "NPC R Toe0 [LToe]", "NPC R Toe0 [RToe]", "NPC R Toe0" })
		};
		auto pelvis = root->GetObjectByName(rig->pelvis);
		for (auto& leg : rig->legs) {
			if (leg.thigh.empty() || leg.calf.empty() || leg.foot.empty())
				return {};
			auto thigh = root->GetObjectByName(leg.thigh);
			auto calf = root->GetObjectByName(leg.calf);
			auto foot = root->GetObjectByName(leg.foot);
			if (!leg.toe.empty() && !LegIK::IsAncestorOf(foot, root->GetObjectByName(leg.toe)))
				leg.toe = RE::BSFixedString{};
			if (!LegIK::IsAncestorOf(pelvis, thigh) || !LegIK::IsAncestorOf(thigh, calf) || !LegIK::IsAncestorOf(calf, foot))
				return {};
		}

		rig->arms[0] = {
			pick({ "NPC L UpperArm [RUar]", "NPC L UpperArm [LUar]", "NPC L UpperArm" }),
			pick({ "NPC L Forearm [RLar]", "NPC L Forearm [LLar]", "NPC L Forearm" }),
			pick({ "NPC L Hand [RHnd]", "NPC L Hand [LHnd]", "NPC L Hand" })
		};
		rig->arms[1] = { pick({ "NPC R UpperArm [RUar]", "NPC R UpperArm" }),
			pick({ "NPC R Forearm [RLar]", "NPC R Forearm" }), pick({ "NPC R Hand [RHnd]", "NPC R Hand" }) };
		// Pick the knuckle on the hand's own chain, before any duplicate helper.
		auto knuckle = [&](size_t side, std::initializer_list<const char*> names) {
			auto& handName = rig->arms[side][2];
			if (!handName.empty()) {
				auto hand = root->GetObjectByName(handName);
				for (auto name : names)
					if (auto n = root->GetObjectByName(name); n && LegIK::IsAncestorOf(hand, n))
						return n->name;
			}
			return RE::BSFixedString{};
		};
		rig->fingers[0] = knuckle(0, { "NPC L Finger20 [RF20]", "NPC L Finger20 [LF20]", "NPC L Finger20", "NPC L Middle1", "NPC L Finger03 [LF03]" });
		rig->fingers[1] = knuckle(1, { "NPC R Finger20 [LF20]", "NPC R Finger20 [RF20]", "NPC R Finger20", "NPC R Middle1", "NPC R Finger03 [RF03]" });
		auto lower = pick({ "NPC Spine1 [Spn1]", "NPC Spine1" });
		if (!lower.empty() && LegIK::IsAncestorOf(root->GetObjectByName(lower), root->GetObjectByName(rig->chest)))
			rig->spine = { lower, rig->chest };
		rig->neck = pick({ "NPC Neck [Neck]1", "NPC Neck [Neck]", "NPC Neck" });
		rig->head = pick({ "NPC Head [Head]", "NPC Head" });
		if (rig->neck.empty() || rig->head.empty() ||
			!LegIK::IsAncestorOf(root->GetObjectByName(rig->neck), root->GetObjectByName(rig->head)))
			return {};
		return rig;
	}
}
