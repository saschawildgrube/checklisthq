'use strict';

class MermaidReactComponent extends WDKReactComponent
{
	constructor(props)
	{
		super(props);
		this.handleMermaidReady = this.handleMermaidReady.bind(this);
		this.handleMermaidError = this.handleMermaidError.bind(this);
	}
	componentDidMount()
	{
		super.componentDidMount();
		window.addEventListener('mermaid-sdk-ready', this.handleMermaidReady);
		window.addEventListener('mermaid-sdk-error', this.handleMermaidError);
		if (this.isMermaidLoaded())
		{
			this.onMermaidReady();
		}
	}
	componentWillUnmount()
	{
		window.removeEventListener('mermaid-sdk-ready', this.handleMermaidReady);
		window.removeEventListener('mermaid-sdk-error', this.handleMermaidError);
		super.componentWillUnmount();
	}
	isMermaidLoaded()
	{
		if (window.MermaidSDK)
		{
			return !!window.MermaidSDK.library;
		}
		return false;
	}
	handleMermaidReady()
	{
		if (this.IsMounted())
		{
			this.forceUpdate();
			this.onMermaidReady();
		}
	}
	handleMermaidError()
	{
		if (this.IsMounted())
		{
			this.forceUpdate();
		}
	}
	onMermaidReady()
	{
	}
	render()
	{
		if (!this.isMermaidLoaded())
		{
			if (window.MermaidSDK)
			{
				if (window.MermaidSDK.error)
				{
					return e('div',
					{
						className: 'mermaid-loading mermaid-error',
						role: 'alert'
					}, 'Unable to load the Mermaid SDK: ' + window.MermaidSDK.error);
				}
			}
			return e('div',
			{
				className: 'mermaid-loading',
				role: 'status',
				'aria-busy': true,
				'aria-label': 'Loading Mermaid'
			}, e('span',
			{
				className: 'mermaid-loading-spinner',
				'aria-hidden': true
			}));
		}
		return this.renderMermaid();
	}
}
