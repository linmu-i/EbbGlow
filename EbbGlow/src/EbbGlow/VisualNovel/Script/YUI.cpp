#include <EbbGlow/VisualNovel/Script/YUI.h>

#include <EbbGlow/VisualNovel/Script/Utility.h>
#include <EbbGlow/UI/YUI/Control.h>
#include <EbbGlow/UI/YUI/LayerCom.h>
#include <EbbGlow/UI/YUI/ScrollContainer/ScrollContainer.h>
#include <EbbGlow/UI/YUI/TextBox/TextBox.h>
#include <EbbGlow/UI/YUI/Transform.h>
#include <EbbGlow/UI/YUI/View.h>
#include <EbbGlow/Utils/Log.h>
#include <EbbGlow/Utils/Types.h>

#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace ebbglow::visualnovel::script
{
	namespace
	{
		core::Layer* ReadLayerField(lua_State* L, int tableIndex, const char* key, core::World2D& world, core::Layer* defaultLayer)
		{
			lua_getfield(L, tableIndex, key);
			core::Layer* result = defaultLayer;
			if (lua_type(L, -1) == LUA_TSTRING)
			{
				const std::string_view layerName = lua_tostring(L, -1);
				if (layerName == "units")
				{
					result = world.getUnitsLayer();
				}
				else if (layerName != "ui")
				{
					lua_pop(L, 1);
					LuaError(L, "Lua script: 'layer' must be \"ui\" or \"units\".");
				}
			}
			else if (!lua_isnil(L, -1))
			{
				lua_pop(L, 1);
				LuaError(L, "Lua script: 'layer' must be \"ui\" or \"units\".");
			}
			lua_pop(L, 1);
			return result;
		}

		std::optional<ui::yui::ScrollContainer::ScrollDirection> ReadScrollDirectionField(lua_State* L, int tableIndex, const char* key)
		{
			lua_getfield(L, tableIndex, key);
			std::optional<ui::yui::ScrollContainer::ScrollDirection> value;
			if (lua_isstring(L, -1))
			{
				const std::string_view direction = lua_tostring(L, -1);
				if (direction == "vertical")
				{
					value = ui::yui::ScrollContainer::ScrollDirection::Vertical;
				}
				else if (direction == "horizontal")
				{
					value = ui::yui::ScrollContainer::ScrollDirection::Horizontal;
				}
				else
				{
					utils::PrintLog(utils::LogLevel::Warning, "Lua script: option '{}' is not \"vertical\" or \"horizontal\", ignored.", key);
				}
			}
			else if (lua_isinteger(L, -1))
			{
				const lua_Integer direction = lua_tointeger(L, -1);
				if (direction == 0)
				{
					value = ui::yui::ScrollContainer::ScrollDirection::Vertical;
				}
				else if (direction == 1)
				{
					value = ui::yui::ScrollContainer::ScrollDirection::Horizontal;
				}
				else
				{
					utils::PrintLog(utils::LogLevel::Warning, "Lua script: option '{}' is not a valid scroll direction, ignored.", key);
				}
			}
			else if (!lua_isnil(L, -1))
			{
				utils::PrintLog(utils::LogLevel::Warning, "Lua script: option '{}' is not a valid scroll direction, ignored.", key);
			}
			lua_pop(L, 1);
			return value;
		}

		struct TransformOptions
		{
			float x = 0.0f;
			float y = 0.0f;
			float pivotX = 0.0f;
			float pivotY = 0.0f;
			float rotation = 0.0f;
			float scale = 1.0f;
		};

		TransformOptions ReadTransformOptions(lua_State* L, int tableIndex)
		{
			TransformOptions options;
			if (auto value = ReadNumberField(L, tableIndex, "x")) options.x = *value;
			if (auto value = ReadNumberField(L, tableIndex, "y")) options.y = *value;
			if (auto value = ReadNumberField(L, tableIndex, "pivotX")) options.pivotX = *value;
			if (auto value = ReadNumberField(L, tableIndex, "pivotY")) options.pivotY = *value;
			if (auto value = ReadNumberField(L, tableIndex, "rotation")) options.rotation = *value;
			if (auto value = ReadNumberField(L, tableIndex, "scale")) options.scale = *value;
			return options;
		}

		struct ControlOptions
		{
			std::optional<Rect> interactiveArea;
			bool isActive = true;
			bool isVisible = true;
		};

		ControlOptions ReadControlOptions(lua_State* L, int tableIndex)
		{
			ControlOptions options;
			if (auto area = ReadRectOptField(L, tableIndex, "interactiveArea"))
			{
				options.interactiveArea = *area;
			}
			if (auto value = ReadBoolField(L, tableIndex, "isActive")) options.isActive = *value;
			if (auto value = ReadBoolField(L, tableIndex, "isVisible")) options.isVisible = *value;
			return options;
		}

		struct ViewPortOptions
		{
			std::optional<Rect> rect;
		};

		ViewPortOptions ReadViewPortOptions(lua_State* L, int tableIndex)
		{
			ViewPortOptions options;
			if (auto rect = ReadRectOptField(L, tableIndex, "rect"))
			{
				options.rect = *rect;
			}
			return options;
		}

		struct LayerOptions
		{
			core::Layer* layer = nullptr;
			core::DrawPriorityT priority = 0;
		};

		LayerOptions ReadLayerOptions(lua_State* L, int tableIndex, core::World2D& world)
		{
			LayerOptions options;
			options.layer = ReadLayerField(L, tableIndex, "layer", world, world.getUiLayer());
			if (auto value = ReadNumberField(L, tableIndex, "priority"))
			{
				options.priority = static_cast<core::DrawPriorityT>(*value);
			}
			return options;
		}

		struct TextBoxOptions
		{
			std::string text;
			float textSize = 32.0f;
			float spacing = 3.0f;
			Color textColor = colors::White;
		};

		TextBoxOptions ReadTextBoxOptions(lua_State* L, int tableIndex)
		{
			TextBoxOptions options;
			if (auto value = ReadStringField(L, tableIndex, "text"))
			{
				options.text = std::move(*value);
			}
			if (auto value = ReadNumberField(L, tableIndex, "textSize"))
			{
				options.textSize = *value;
			}
			else if (auto fontSize = ReadNumberField(L, tableIndex, "fontSize"))
			{
				options.textSize = *fontSize;
			}
			if (auto value = ReadNumberField(L, tableIndex, "spacing"))
			{
				options.spacing = *value;
			}
			if (auto value = ReadColorField(L, tableIndex, "textColor"))
			{
				options.textColor = *value;
			}
			else if (auto colorValue = ReadColorField(L, tableIndex, "color"))
			{
				options.textColor = *colorValue;
			}
			return options;
		}

		struct ScrollContainerOptions
		{
			core::entity panelId = core::InvalidEntity;
			ui::yui::ScrollContainer::ScrollDirection direction = ui::yui::ScrollContainer::ScrollDirection::Vertical;
			float height = 0.0f;
			float maxOffsetY = 0.0f;
			float minOffsetY = 0.0f;
			float offsetY = 0.0f;
			float width = 0.0f;
			float maxOffsetX = 0.0f;
			float minOffsetX = 0.0f;
			float offsetX = 0.0f;
			float speed = 1.0f;
		};

		ScrollContainerOptions ReadScrollContainerOptions(lua_State* L, int tableIndex)
		{
			ScrollContainerOptions options;
			if (auto value = ReadEntityField(L, tableIndex, "panelId")) options.panelId = *value;
			if (auto value = ReadScrollDirectionField(L, tableIndex, "direction")) options.direction = *value;
			if (auto value = ReadNumberField(L, tableIndex, "height")) options.height = *value;
			if (auto value = ReadNumberField(L, tableIndex, "maxOffsetY")) options.maxOffsetY = *value;
			if (auto value = ReadNumberField(L, tableIndex, "minOffsetY")) options.minOffsetY = *value;
			if (auto value = ReadNumberField(L, tableIndex, "offsetY")) options.offsetY = *value;
			if (auto value = ReadNumberField(L, tableIndex, "width")) options.width = *value;
			if (auto value = ReadNumberField(L, tableIndex, "maxOffsetX")) options.maxOffsetX = *value;
			if (auto value = ReadNumberField(L, tableIndex, "minOffsetX")) options.minOffsetX = *value;
			if (auto value = ReadNumberField(L, tableIndex, "offsetX")) options.offsetX = *value;
			if (auto value = ReadNumberField(L, tableIndex, "speed")) options.speed = *value;
			return options;
		}
	}

	int YUICreateTransformCom(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);

		if (!lua_isnoneornil(L, 2) && !lua_istable(L, 2))
		{
			LuaError(L, "YUICreateTransformCom: options must be a table.");
		}
		const int options = lua_istable(L, 2) ? 2 : PushEmptyOptionsTable(L);
		const TransformOptions transform = ReadTransformOptions(L, options);

		context.world->createUnit(id, ui::yui::TransformCom{
			.transform = ui::yui::Transform{
				.position = { transform.x, transform.y },
				.pivot = { transform.pivotX, transform.pivotY },
				.rotation = transform.rotation,
				.scale = transform.scale
			}
		});
		return 0;
	}

	int YUICreateControlCom(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);

		if (!lua_isnoneornil(L, 2) && !lua_istable(L, 2))
		{
			LuaError(L, "YUICreateControlCom: options must be a table.");
		}
		const int options = lua_istable(L, 2) ? 2 : PushEmptyOptionsTable(L);
		const ControlOptions control = ReadControlOptions(L, options);

		context.world->createUnit(id, ui::yui::ControlCom{
			.interactiveArea = control.interactiveArea,
			.isActive = control.isActive,
			.isVisible = control.isVisible
		});
		return 0;
	}

	int YUICreateViewPortCom(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);

		if (!lua_isnoneornil(L, 2) && !lua_istable(L, 2))
		{
			LuaError(L, "YUICreateViewPortCom: options must be a table.");
		}
		const int options = lua_istable(L, 2) ? 2 : PushEmptyOptionsTable(L);
		const ViewPortOptions viewPort = ReadViewPortOptions(L, options);

		context.world->createUnit(id, ui::yui::ViewPortCom{ .rect = viewPort.rect });
		return 0;
	}

	int YUICreateLayerCom(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);

		core::Layer* layer = context.world->getUiLayer();
		core::DrawPriorityT priority = 0;

		if (lua_type(L, 2) == LUA_TNUMBER)
		{
			priority = static_cast<core::DrawPriorityT>(lua_tonumber(L, 2));
		}
		else if (lua_istable(L, 2))
		{
			const LayerOptions options = ReadLayerOptions(L, 2, *context.world);
			layer = options.layer;
			priority = options.priority;
		}
		else if (!lua_isnoneornil(L, 2))
		{
			LuaError(L, "YUICreateLayerCom: expected a priority number or an options table.");
		}

		context.world->createUnit(id, ui::yui::LayerCom{ .layer = layer, .priority = priority });
		return 0;
	}

	int YUICreateTextBoxCom(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);

		if (!lua_isnoneornil(L, 2) && !lua_istable(L, 2))
		{
			LuaError(L, "YUICreateTextBoxCom: options must be a table.");
		}
		const int options = lua_istable(L, 2) ? 2 : PushEmptyOptionsTable(L);
		const TextBoxOptions textBox = ReadTextBoxOptions(L, options);

		context.world->createUnit(id, ui::yui::TextBox{
			.text = textBox.text,
			.textSize = textBox.textSize,
			.spacing = textBox.spacing,
			.font = context.defaultFont,
			.textColor = textBox.textColor
		});
		return 0;
	}

	int YUICreateScrollContainerCom(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);

		if (!lua_isnoneornil(L, 2) && !lua_istable(L, 2))
		{
			LuaError(L, "YUICreateScrollContainerCom: options must be a table.");
		}
		const int options = lua_istable(L, 2) ? 2 : PushEmptyOptionsTable(L);
		const ScrollContainerOptions scroll = ReadScrollContainerOptions(L, options);
		if (scroll.panelId == core::InvalidEntity)
		{
			LuaError(L, "YUICreateScrollContainerCom: 'panelId' is required.");
		}

		context.world->createUnit(id, ui::yui::ScrollContainer{
			.panelId = scroll.panelId,
			.direction = scroll.direction,
			.height = scroll.height,
			.maxOffsetY = scroll.maxOffsetY,
			.minOffsetY = scroll.minOffsetY,
			.offsetY = scroll.offsetY,
			.width = scroll.width,
			.maxOffsetX = scroll.maxOffsetX,
			.minOffsetX = scroll.minOffsetX,
			.offsetX = scroll.offsetX,
			.speed = scroll.speed
		});
		return 0;
	}

	int YUITransformAttachTo(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto child = GetEntityArg(L, 1);
		const auto parent = GetEntityArg(L, 2);
		ui::yui::TransformAttachTo(*context.world, child, parent);
		return 0;
	}

	int YUIControlAttachTo(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto child = GetEntityArg(L, 1);
		const auto parent = GetEntityArg(L, 2);
		ui::yui::ControlAttachTo(*context.world, child, parent);
		return 0;
	}

	int YUIViewPortAttachTo(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto child = GetEntityArg(L, 1);
		const auto parent = GetEntityArg(L, 2);
		ui::yui::ViewPortAttachTo(*context.world, child, parent);
		return 0;
	}

	int YUICreateTextBox(lua_State* L)
	{
		auto& context = GetContext(L);
		if (!lua_isnoneornil(L, 1) && !lua_istable(L, 1))
		{
			LuaError(L, "YUICreateTextBox: options must be a table.");
		}
		const int options = lua_istable(L, 1) ? 1 : PushEmptyOptionsTable(L);

		const TransformOptions transform = ReadTransformOptions(L, options);
		const ControlOptions control = ReadControlOptions(L, options);
		const ViewPortOptions viewPort = ReadViewPortOptions(L, options);
		const LayerOptions layer = ReadLayerOptions(L, options, *context.world);
		const TextBoxOptions textBox = ReadTextBoxOptions(L, options);
		const auto parent = ReadEntityField(L, options, "parent").value_or(context.virtualCanvas);

		const auto id = context.world->getNewId();
		context.world->createUnit(id,
			ui::yui::TransformCom{
				.transform = ui::yui::Transform{
					.position = { transform.x, transform.y },
					.pivot = { transform.pivotX, transform.pivotY },
					.rotation = transform.rotation,
					.scale = transform.scale
				}
			},
			ui::yui::ControlCom{
				.interactiveArea = control.interactiveArea,
				.isActive = control.isActive,
				.isVisible = control.isVisible
			},
			ui::yui::ViewPortCom{ .rect = viewPort.rect },
			ui::yui::LayerCom{ .layer = layer.layer, .priority = layer.priority },
			ui::yui::TextBox{
				.text = textBox.text,
				.textSize = textBox.textSize,
				.spacing = textBox.spacing,
				.font = context.defaultFont,
				.textColor = textBox.textColor
			}
		);

		ui::yui::TransformAttachTo(*context.world, id, parent);
		ui::yui::ControlAttachTo(*context.world, id, parent);
		ui::yui::ViewPortAttachTo(*context.world, id, parent);

		lua_pushinteger(L, static_cast<lua_Integer>(id.toUI64()));
		return 1;
	}

	int YUICreateScrollContainer(lua_State* L)
	{
		auto& context = GetContext(L);
		if (!lua_isnoneornil(L, 1) && !lua_istable(L, 1))
		{
			LuaError(L, "YUICreateScrollContainer: options must be a table.");
		}
		const int options = lua_istable(L, 1) ? 1 : PushEmptyOptionsTable(L);

		const TransformOptions transform = ReadTransformOptions(L, options);
		const ControlOptions control = ReadControlOptions(L, options);
		const ViewPortOptions viewPort = ReadViewPortOptions(L, options);
		const LayerOptions layer = ReadLayerOptions(L, options, *context.world);
		const ScrollContainerOptions scroll = ReadScrollContainerOptions(L, options);
		if (scroll.panelId == core::InvalidEntity)
		{
			LuaError(L, "YUICreateScrollContainer: 'panelId' is required.");
		}
		const auto parent = ReadEntityField(L, options, "parent").value_or(context.virtualCanvas);

		const auto id = context.world->getNewId();
		context.world->createUnit(id,
			ui::yui::TransformCom{
				.transform = ui::yui::Transform{
					.position = { transform.x, transform.y },
					.pivot = { transform.pivotX, transform.pivotY },
					.rotation = transform.rotation,
					.scale = transform.scale
				}
			},
			ui::yui::ControlCom{
				.interactiveArea = control.interactiveArea,
				.isActive = control.isActive,
				.isVisible = control.isVisible
			},
			ui::yui::ViewPortCom{ .rect = viewPort.rect },
			ui::yui::LayerCom{ .layer = layer.layer, .priority = layer.priority },
			ui::yui::ScrollContainer{
				.panelId = scroll.panelId,
				.direction = scroll.direction,
				.height = scroll.height,
				.maxOffsetY = scroll.maxOffsetY,
				.minOffsetY = scroll.minOffsetY,
				.offsetY = scroll.offsetY,
				.width = scroll.width,
				.maxOffsetX = scroll.maxOffsetX,
				.minOffsetX = scroll.minOffsetX,
				.offsetX = scroll.offsetX,
				.speed = scroll.speed
			}
		);

		ui::yui::TransformAttachTo(*context.world, id, parent);
		ui::yui::ControlAttachTo(*context.world, id, parent);
		ui::yui::ViewPortAttachTo(*context.world, id, parent);

		lua_pushinteger(L, static_cast<lua_Integer>(id.toUI64()));
		return 1;
	}

	int YUISetTransform(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);
		if (!lua_istable(L, 2))
		{
			LuaError(L, "YUISetTransform: options must be a table.");
		}
		auto* transform = GetWritableComponent<ui::yui::TransformCom>(*context.world, id);
		if (!transform)
		{
			LuaError(L, "YUISetTransform: TransformCom not found.");
		}

		if (auto value = ReadNumberField(L, 2, "x")) transform->transform.position.x = *value;
		if (auto value = ReadNumberField(L, 2, "y")) transform->transform.position.y = *value;
		if (auto value = ReadNumberField(L, 2, "pivotX")) transform->transform.pivot.x = *value;
		if (auto value = ReadNumberField(L, 2, "pivotY")) transform->transform.pivot.y = *value;
		if (auto value = ReadNumberField(L, 2, "rotation")) transform->transform.rotation = *value;
		if (auto value = ReadNumberField(L, 2, "scale")) transform->transform.scale = *value;
		return 0;
	}

	int YUISetControl(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);
		if (!lua_istable(L, 2))
		{
			LuaError(L, "YUISetControl: options must be a table.");
		}
		auto* control = GetWritableComponent<ui::yui::ControlCom>(*context.world, id);
		if (!control)
		{
			LuaError(L, "YUISetControl: ControlCom not found.");
		}

		if (auto area = ReadRectOptField(L, 2, "interactiveArea"))
		{
			control->interactiveArea = *area;
		}
		if (auto value = ReadBoolField(L, 2, "isActive")) control->isActive = *value;
		if (auto value = ReadBoolField(L, 2, "isVisible")) control->isVisible = *value;
		return 0;
	}

	int YUISetViewPort(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);
		if (!lua_istable(L, 2))
		{
			LuaError(L, "YUISetViewPort: options must be a table.");
		}
		auto* viewPort = GetWritableComponent<ui::yui::ViewPortCom>(*context.world, id);
		if (!viewPort)
		{
			LuaError(L, "YUISetViewPort: ViewPortCom not found.");
		}

		if (auto rect = ReadRectOptField(L, 2, "rect"))
		{
			viewPort->rect = *rect;
		}
		return 0;
	}

	int YUISetLayer(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);
		if (!lua_istable(L, 2))
		{
			LuaError(L, "YUISetLayer: options must be a table.");
		}
		auto* layer = GetWritableComponent<ui::yui::LayerCom>(*context.world, id);
		if (!layer)
		{
			LuaError(L, "YUISetLayer: LayerCom not found.");
		}

		layer->layer = ReadLayerField(L, 2, "layer", *context.world, layer->layer);
		if (auto value = ReadNumberField(L, 2, "priority"))
		{
			layer->priority = static_cast<core::DrawPriorityT>(*value);
		}
		return 0;
	}

	int YUISetTextBox(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);
		if (!lua_istable(L, 2))
		{
			LuaError(L, "YUISetTextBox: options must be a table.");
		}
		auto* textBox = GetWritableComponent<ui::yui::TextBox>(*context.world, id);
		if (!textBox)
		{
			LuaError(L, "YUISetTextBox: TextBox not found.");
		}

		if (auto value = ReadStringField(L, 2, "text"))
		{
			textBox->text = std::move(*value);
		}
		if (auto value = ReadNumberField(L, 2, "textSize"))
		{
			textBox->textSize = *value;
		}
		else if (auto fontSize = ReadNumberField(L, 2, "fontSize"))
		{
			textBox->textSize = *fontSize;
		}
		if (auto value = ReadNumberField(L, 2, "spacing"))
		{
			textBox->spacing = *value;
		}
		if (auto value = ReadColorField(L, 2, "textColor"))
		{
			textBox->textColor = *value;
		}
		else if (auto colorValue = ReadColorField(L, 2, "color"))
		{
			textBox->textColor = *colorValue;
		}
		return 0;
	}

	int YUISetScrollContainer(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);
		if (!lua_istable(L, 2))
		{
			LuaError(L, "YUISetScrollContainer: options must be a table.");
		}
		auto* scroll = GetWritableComponent<ui::yui::ScrollContainer>(*context.world, id);
		if (!scroll)
		{
			LuaError(L, "YUISetScrollContainer: ScrollContainer not found.");
		}

		if (auto panelId = ReadEntityField(L, 2, "panelId"))
		{
			if (*panelId == core::InvalidEntity)
			{
				LuaError(L, "YUISetScrollContainer: 'panelId' must be a valid entity id.");
			}
			scroll->panelId = *panelId;
		}
		if (auto value = ReadScrollDirectionField(L, 2, "direction")) scroll->direction = *value;
		if (auto value = ReadNumberField(L, 2, "height")) scroll->height = *value;
		if (auto value = ReadNumberField(L, 2, "maxOffsetY")) scroll->maxOffsetY = *value;
		if (auto value = ReadNumberField(L, 2, "minOffsetY")) scroll->minOffsetY = *value;
		if (auto value = ReadNumberField(L, 2, "offsetY")) scroll->offsetY = *value;
		if (auto value = ReadNumberField(L, 2, "width")) scroll->width = *value;
		if (auto value = ReadNumberField(L, 2, "maxOffsetX")) scroll->maxOffsetX = *value;
		if (auto value = ReadNumberField(L, 2, "minOffsetX")) scroll->minOffsetX = *value;
		if (auto value = ReadNumberField(L, 2, "offsetX")) scroll->offsetX = *value;
		if (auto value = ReadNumberField(L, 2, "speed")) scroll->speed = *value;
		return 0;
	}

	int YUISetPosition(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);
		if (!lua_isnumber(L, 2) || !lua_isnumber(L, 3))
		{
			LuaError(L, "YUISetPosition: x and y must be numbers.");
		}
		auto* transform = GetWritableComponent<ui::yui::TransformCom>(*context.world, id);
		if (!transform)
		{
			LuaError(L, "YUISetPosition: TransformCom not found.");
		}
		transform->transform.position.x = static_cast<float>(lua_tonumber(L, 2));
		transform->transform.position.y = static_cast<float>(lua_tonumber(L, 3));
		return 0;
	}

	int YUISetVisible(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);
		auto* control = GetWritableComponent<ui::yui::ControlCom>(*context.world, id);
		if (!control)
		{
			LuaError(L, "YUISetVisible: ControlCom not found.");
		}
		control->isVisible = (lua_toboolean(L, 2) != 0);
		return 0;
	}

	int YUISetActive(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);
		auto* control = GetWritableComponent<ui::yui::ControlCom>(*context.world, id);
		if (!control)
		{
			LuaError(L, "YUISetActive: ControlCom not found.");
		}
		control->isActive = (lua_toboolean(L, 2) != 0);
		return 0;
	}

	int YUISetText(lua_State* L)
	{
		auto& context = GetContext(L);
		const auto id = GetEntityArg(L, 1);
		auto* textBox = GetWritableComponent<ui::yui::TextBox>(*context.world, id);
		if (!textBox)
		{
			LuaError(L, "YUISetText: TextBox not found.");
		}
		if (!lua_isstring(L, 2))
		{
			LuaError(L, "YUISetText: text must be a string.");
		}
		textBox->text = lua_tostring(L, 2);
		return 0;
	}
}
