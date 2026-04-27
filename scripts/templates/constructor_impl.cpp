{% if constructor.unimplemented %}
{% include 'unimpl_constructor_impl.cpp' ignore missing %}
{% else %}
{% import 'util.cpp' as util_macro %}
{%- macro test_macro_a() -%}
    {% if max_arg == 0 %}
    result = new {{name}}({{call_with}});
    {% elif uniformed_call %}
    result = new {{name}}({{call_with_comma}}{{ 'value'|to_arg_syntax(0, max_arg) }});
    {% else %}
    if (validArgCount == {{min_passing_count|string}}) {
        {% if min_passing_count == 0 %}
        result = new {{name}}({{call_with}});
        {% else %}
        result = new {{name}}({{call_with_comma}}{{'value'|to_arg_syntax(0, min_passing_count)}});
        {% endif %}
        {% for count in range(min_passing_count + 1, max_arg + 1) %}
    } else if (validArgCount == {{count|string}}) {
        result = new {{name}}({{call_with_comma}}{{'value'|to_arg_syntax(0, count)}});
        {% endfor %}
    }
    {% endif %}
{%- endmacro -%}
{% if constructor.custom %}
extern ValueRef* {{ name|lower }}Constructor(ExecutionStateRef* state, ValueRef* thisValue, size_t argc, ValueRef** argv, OptionalRef<ObjectRef> newTarget);

{% else %}
static ValueRef* {{ name|lower }}Constructor(ExecutionStateRef* state, ValueRef* thisValue, size_t argc, ValueRef** argv, OptionalRef<ObjectRef> newTarget)
{
    {% set max_arg = constructor.arguments|length %}
    {% set min_passing_count = constructor.min_passing_count|default(0) %}
    {% set min_passed_count = constructor.min_passed_count|default(0) %}
    {% set uniformed_call = (max_arg == min_passing_count) %}
    {% set need_counting = (not uniformed_call) and max_arg - constructor.min_passed_count > 1 %}
    if (!newTarget) {
        COMPOSE_MESSAGE(msg, CALLED_CONSTRUCTOR_WITHOUT_NEW, "{{ name }}");
        THROW_EXCEPTION(msg);
    }

    {% if constructor.cereactions %}
    CustomElementReactionStack reactionStack;
    {% endif %}

    {% if min_passed_count != 0 %}
    size_t argCount = argc;
    if (argCount < {{ min_passed_count }}) {
        {% set size = min_passed_count|digit + 1 %}
        char buffer[{{ size }}];
        snprintf(buffer, {{ size }}, "%zu", argCount);
        COMPOSE_MESSAGE(reason, ARGS_NOT_ENOUGH, "{{ min_passed_count }}", buffer);
        COMPOSE_MESSAGE(msg, FAILED_TO_CONSTRUCT, "{{ name }}", reason);
        THROW_EXCEPTION(msg);
    }
    {% endif %}
    {% if not uniformed_call %}
    size_t validArgCount = {{ constructor.arguments|length }};
    {% endif %}
    {% if need_counting %}
    bool argCounting = true;
    {% endif %}
    {% for arg in constructor.arguments %}
        {% if loop.index - 1 < min_passed_count %}
    ValueRef* arg{{loop.index - 1}} = argv[{{loop.index - 1}}];
        {% else %}
    ValueRef* arg{{loop.index - 1}} = (argc > {{loop.index - 1}}) ? argv[{{loop.index - 1}}] : ValueRef::createUndefined();
        {% endif %}
    {% endfor %}
    {% for idx in range(0, max_arg) %}
    {% set ridx = max_arg - idx - 1 -%}
    {% set names = {'name': name, 'aname': 'arg%d'|format(ridx), 'vname': 'value%d'|format(ridx)} %}
    {{ util_macro.handle_arg(constructor.arguments[ridx], names, need_counting=need_counting)|trim }}
    {% endfor %}
    {{ name }}* result = nullptr;
    {% set call_with = 'callWith' if constructor.call_with else '' %}
    {% set call_with_comma = 'callWith, ' if call_with|length > 0 else '' %}
    {% if constructor.call_with  == 'Document' %}
    Document* callWith = fetchDocument(state->context());
    {% elif constructor.call_with  == 'Starfish' %}
    Starfish* callWith = fetchStarfish(state->context());
    {% elif constructor.call_with  == 'Window' %}
    Window* callWith = fetchWindow(state->context());
    {% elif constructor.call_with  == 'ExecutionContext' %}
    ExecutionContext* callWith = fetchExecutionContext(state->context());
    {% elif constructor.call_with  == 'ScriptBindingInstance' %}
    ScriptBindingInstance* callWith = fetchScriptBindingInstance(state->context());
    {% endif %}
    // Call native function (nargs: {{max_arg if uniformed_call else '%s-%s'|format(min_passing_count, max_arg)}})
    {% if constructor.raises_exception %}
    try {
        {{ test_macro_a()|trim()|indent(4) }}
    } catch (DOMException* e) {
        state->throwException(e->scriptValue());
        STARFISH_RELEASE_ASSERT_SHOULD_NOT_BE_HERE();
    }
    {% else %}
    {{ test_macro_a()|trim() }}
    {% endif %}

    if (newTarget.value() != fetchScriptBindingInstance(state->context())->fn{{ name }}()) {
        ValueRef* proto = ValueRef::createUndefined();
        if (newTarget->isFunctionObject()) {
            proto = newTarget->asFunctionObject()->getFunctionPrototype(state);
        } else {
            proto = newTarget->get(state, scriptStringPrototype(fetchScriptBindingInstance(state->context())));
        }
        result->scriptObject()->setPrototype(state, proto);
    }

    return result->scriptValue();
}

{% endif %}
{% endif %}
